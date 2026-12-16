"""How a tool fails or stops, runs a child, and reads, writes and removes files.

A tool under tools/ reports each failure it handles through fail(), as
TOOLCHAIN.md#tools gives. stoppable() has a hangup, ^\\ or TERM stop a tool
as ^C does, and run_child() runs a child that such a stop or ^C kills. content()
reads a file whole, save() writes one, and publish() replaces one whole, so
that a reader finds its old contents or its new. remove() removes files.
spread() shares work out over processes, and reused() keeps what work gave
for a later run.
"""

import contextlib
import hashlib
import os
import pickle
import re
import signal
import subprocess
import sys
from functools import lru_cache
from multiprocessing import get_context
from pathlib import Path

# the stops and ^Cs that land while run_child() starts a child, which it
# raises once it holds the child. None while it starts none, when stop()
# raises a stop as it lands
held = None
# the work and the items spread() is sharing out, which each process it forks
# takes from here, so that only an item's place and its result cross between
# processes
spreading = None
# in a process spread() forked: whether it is on an item, and whether it was
# told to stop there
working = stopped = False
# the signals that stop a tool
STOPS = signal.SIGHUP, signal.SIGINT, signal.SIGQUIT, signal.SIGTERM


def fail(*problems):
    """Exit with status 1, writing each line of each problem to stderr after the tool's name."""
    tool = Path(sys.argv[0]).stem
    raise SystemExit('\n'.join(f'{tool}: {line}' for problem in problems for line in str(problem).splitlines()))


def stoppable():
    """Have a hangup, ^\\ or TERM raise SystemExit with status 128 plus the
    signal's number, as ^C raises KeyboardInterrupt. A signal ignored at the
    start, as under nohup, stays ignored."""
    for number in (signal.SIGHUP, signal.SIGQUIT, signal.SIGTERM):
        if signal.getsignal(number) != signal.SIG_IGN:
            signal.signal(number, stop)


def stop(number, _):
    """stoppable()'s handler, and ^C's while run_child() starts a child: raise
    SystemExit with status 128 plus number, or hold number while run_child()
    starts a child."""
    if held is None:
        sys.exit(128 + number)
    held.append(number)


def raise_held():
    """Stop holding stops, as run_child() has started a child or failed to,
    and raise the first that landed: KeyboardInterrupt for ^C, else
    SystemExit with status 128 plus its number."""
    global held
    landed, held = held, None
    if landed and landed[0] == signal.SIGINT:
        raise KeyboardInterrupt
    if landed:
        sys.exit(128 + landed[0])


def run_child(argv, input=None, **options):
    """As subprocess.run(argv, input=input, **options), where options are
    Popen's, except that ^C, or a stop stoppable() raises, kills the child and
    waits for it wherever it lands. subprocess.run() kills the child only once
    Popen has returned it, so a stop that lands while Popen starts the child
    leaves it running. run_child() holds such a stop in stop() until Popen
    returns, then raises it, and ^C too where ^C raises KeyboardInterrupt, as
    Python sets it. It blocks no signal to hold one, as the child would keep
    the signal blocked through exec."""
    global held
    interrupt = signal.getsignal(signal.SIGINT) is signal.default_int_handler
    held = []
    try:
        if interrupt:
            signal.signal(signal.SIGINT, stop)
        child = subprocess.Popen(argv, stdin=None if input is None else subprocess.PIPE, **options)
    except BaseException:
        if interrupt:
            signal.signal(signal.SIGINT, signal.default_int_handler)
        raise_held()
        raise
    with child:
        try:
            # ^C raises as it lands from here, and a stop held while Popen
            # started the child raises in raise_held()
            if interrupt:
                signal.signal(signal.SIGINT, signal.default_int_handler)
            raise_held()
            output, errors = child.communicate(input)
        except BaseException:
            child.kill()
            raise
    return subprocess.CompletedProcess(argv, child.returncode, output, errors)


def content(path):
    """The bytes of the file at path. One that can't be read fails, naming it."""
    try:
        return Path(path).read_bytes()
    except OSError as error:
        fail(f'{path}: {error.strerror}')


def save(path, data):
    """Write data, bytes, to the file at path. One that can't be written
    fails, naming it. A write that fails partway can leave part of data in
    the file."""
    try:
        Path(path).write_bytes(data)
    except OSError as error:
        fail(f'{path}: {error.strerror}')


def publish(path, data):
    """Replace the file at path with data, bytes or a string it writes as
    UTF-8. It writes data to a temporary file beside path and renames that
    to path, so that a reader finds the old contents or the new. The
    temporary file's name holds the process's ID, and publish() fails where
    a file of that name exists, so it writes through no other file and
    removes no other. Missing directories are made. A file it can't write
    fails, naming it, and is left as it was."""
    path = Path(path)
    if isinstance(data, str):
        data = data.encode()
    temporary = path.with_name(f'{path.name}.{os.getpid()}.tmp')
    try:
        path.parent.mkdir(parents=True, exist_ok=True)
        file = open(temporary, 'xb')
    except OSError as error:
        fail(f'{error.filename}: {error.strerror}')
    try:
        with file:
            file.write(data)
        os.replace(temporary, path)
    except OSError as error:
        fail(f'{path}: {error.strerror}')
    finally:
        with contextlib.suppress(OSError):
            temporary.unlink()


def remove(paths):
    """Remove each file of paths that exists. Once it has tried each, it
    fails, naming each it can't remove."""
    problems = []
    for path in paths:
        try:
            path.unlink(missing_ok=True)
        except OSError as error:
            problems.append(f'{path}: {error.strerror}')
    if problems:
        fail(*problems)


def jobs():
    """How many processes spread() runs at once: N under a make run with -jN,
    1 under a make run without -j, and as many as the host has CPUs under
    a make run with a bare -j or outside make."""
    given = re.search(r'(?:^|\s)-j(\d*)(?=\s|$)', os.environ.get('MAKEFLAGS', ''))
    if given and given[1]:
        return int(given[1])
    return 1 if 'MAKELEVEL' in os.environ and not given else os.cpu_count() or 1


def spread(work, items):
    """[work(item) for item in items], worked out over jobs() processes. Each
    is forked of this one, so work and items can be anything this process
    holds, and what work returns is pickled. What work changes stays in its
    process, files aside. Where work fails or raises on items, spread()
    raises what the first of them in order raised, as the list would. It
    then stops the processes, as it does where a stop or ^C lands."""
    global spreading
    items = list(items)
    count = min(jobs(), len(items))
    if count < 2 or spreading:
        return [work(item) for item in items]
    spreading, found = (work, items), []
    try:
        # each process starts with the stops blocked, and spread_start()
        # unblocks them once its own handlers are set. This process's
        # handlers would raise there, and what they raise could leave the
        # fork and run on as this process
        blocked = signal.pthread_sigmask(signal.SIG_BLOCK, STOPS)
        try:
            pool = get_context('fork').Pool(count, spread_start, (blocked,))
        finally:
            signal.pthread_sigmask(signal.SIG_SETMASK, blocked)
        # the with block's end sends each process TERM, on which its
        # run_child() kills its child
        with pool:
            for raised, result in pool.imap(spread_one, range(len(items)), max(1, len(items) // (count * 16))):
                if raised:
                    raise result
                found.append(result)
    finally:
        spreading = None
    return found


def spread_start(blocked):
    """Have a process spread() forked stop on TERM alone, which spread()
    sends it once a stop or ^C lands in its own. blocked is the signals to
    leave blocked."""
    for number in STOPS:
        if signal.getsignal(number) != signal.SIG_IGN:
            signal.signal(number, spread_stop if number == signal.SIGTERM else lambda *_: None)
    signal.pthread_sigmask(signal.SIG_SETMASK, blocked)


def spread_stop(number, frame):
    """End a process spread() forked: at once between items, and within one
    as stop() ends a tool, so that run_child() kills its child."""
    global stopped
    if not working:
        os._exit(1)
    if not stopped:
        stopped = True
        stop(number, frame)


def spread_one(at):
    """The work spread() is sharing out, on its item at place at, as (False,
    its result), or (True, what it raised). A process told to stop ends
    here."""
    global working
    work, items = spreading
    try:
        working = True
        try:
            found = False, work(items[at])
        except BaseException as error:
            found = True, error
        working = False
    finally:
        if stopped:
            os._exit(1)
    return found


def digest(path):
    """The SHA-256 of the file at path, in hex. A run reads a file once while
    its time and size hold. It fails as content() does."""
    try:
        status = os.stat(path)
    except OSError as error:
        fail(f'{path}: {error.strerror}')
    return digested(os.path.abspath(path), status.st_mtime_ns, status.st_size, status.st_ino)


@lru_cache(maxsize=None)
def digested(path, *_):
    """digest() of the file at path, as it lies under the stamp the rest give."""
    return hashlib.sha256(content(path)).hexdigest()


@lru_cache(maxsize=None)
def tools_digest():
    """The hash of the tools this run has loaded, so that what one of them
    worked out isn't reused once any of them changes."""
    here = Path(__file__).resolve().parent
    loaded = {Path(module.__file__).resolve() for module in list(sys.modules.values())
              if getattr(module, '__file__', None)}
    return hashlib.sha256(''.join(sorted(f'{path.name} {digest(path)}\n' for path in loaded
                                         if path.parent == here)).encode()).hexdigest()


def reused(records, work, stands=lambda item, found: True):
    """{item: work(item)}, or for an item what work gave when its record was
    written, where work would read the same now. records gives each item's
    record, a file's path, and reads, which says all that work reads of the
    item: a list of values, each whose repr() is its value, as a file's
    digest(). The tools' own code counts among it. stands(item, found) says
    whether a record's result still holds. The items whose result is worked
    out anew share spread(), and the rest start no process. A record holds
    reads' hash and the pickled result."""
    keys, found = {}, {}
    for item, (path, reads) in records.items():
        key = keys[item] = hashlib.sha256('\0'.join([tools_digest(), *map(repr, reads)]).encode()).digest()
        with contextlib.suppress(OSError):
            held_before = Path(path).read_bytes()
            if held_before[:len(key)] == key:
                result = pickle.loads(held_before[len(key):])
                if stands(item, result):
                    found[item] = result

    def anew(item):
        result = work(item)
        publish(records[item][0], keys[item] + pickle.dumps(result, pickle.HIGHEST_PROTOCOL))
        return result

    missed = [item for item in records if item not in found]
    found.update(zip(missed, spread(anew, missed)))
    return {item: found[item] for item in records}
