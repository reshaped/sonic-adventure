/* collision meshes on SH4ZAM. make dc compiles this in place of
 * src/collision/mesh.src. mesh.src says how a search walks its window, and
 * where its walks go wrong. the dots, crosses, squared lengths, FTRVs and
 * FSRRAs are SH4ZAM's. each other step is mesh.src's product, sum or test,
 * in mesh.src's order */
#include <math.h>
#include <mathf.h>
#include <ninja.h>
#include <sh4zam/shz_mem.h>

#include "collision/mesh.h"
#include "collision/polygon.h"

/* mesh.h points each call of polygon_find_heights outside polygon.c at
 * polygon.c's indexed search. here the name is the shipped search's, which
 * the indexed one falls back to */
#undef polygon_find_heights

/* the buckets a new mesh's polygons sort into by z. each is a list's first
 * and last polygons, and takes 16 of z, 1 << BUCKET_BITS */
#define BUCKETS 128
#define BUCKET_BITS 4

/* a polygon is near the point when its center's squared distance is at most
 * its radius plus this. the radius is a square already, and this is 30
 * squared */
#define MESH_MARGIN 900.0F
/* Ninja angles in a radian, 65536 / 2 pi or 10430.38, cut to 10430 */
#define ANGLE_PER_RADIAN 10430.0F
/* a polygon is edge-on when its normal's y squared is no more than this,
 * 0.0001 or H'38D1B717. that y is twice the area of the polygon's projection
 * on x and z. the level divides by it */
#define EDGE_ON_Y2 0x1.a36e2ep-14F
/* how far below and above the point's y a height query's levels start */
#define LEVEL_START 220.0F

struct bucket {
    struct polygon *first;
    struct polygon *last;
};

/* these data link after 1ST_READ.BIN's other data. mesh.src keeps them in
 * its code. mesh_found says whether the search under way has taken a
 * surface, and the search returns it */
LINKED_LAST_DATA(free_polygons) static struct polygon *free_polygons;
LINKED_LAST_DATA(free_meshes) static struct collision_mesh *free_meshes;
LINKED_LAST_DATA(collision_mesh_list)
struct collision_mesh *collision_mesh_list;
LINKED_LAST_DATA(mesh_found) static Bool mesh_found;
LINKED_LAST_DATA(mesh_buckets)
static struct bucket mesh_buckets[BUCKETS] __attribute__((aligned(32)));

void polygon_pool_init(struct polygon *polygons, int count)
{
    Uint32 left = (Uint32)count - 1;

    free_polygons = polygons;
    do {
        polygons->next = polygons + 1;
        polygons++;
    } while (--left != 0);
    polygons->next = NULL;
}

struct polygon *collision_mesh_add_polygon(struct collision_mesh *mesh)
{
    struct polygon *polygon = free_polygons;
    struct polygon *rest = polygon->next;
    struct polygon *first;

    if (rest == NULL) {
        return NULL;
    }
    free_polygons = rest;
    first = mesh->polygons;
    polygon->next = first;
    if (first != NULL) {
        first->prev = polygon;
    } else {
        mesh->last = polygon;
    }
    mesh->polygons = polygon;
    polygon->prev = NULL;
    return polygon;
}

void collision_mesh_pool_init(struct collision_mesh *meshes, int count)
{
    Uint32 left = (Uint32)count - 1;

    free_meshes = meshes;
    do {
        meshes->next = meshes + 1;
        meshes++;
    } while (--left != 0);
    meshes->next = NULL;
    collision_mesh_list = NULL;
}

/* the first mesh's prev: collision_mesh_list's address, negated. mesh.src
 * tells it from a mesh by its sign, as a mesh's address in P1 is negative.
 * this compares it for equality, which gives the same on the SH-4 and reads
 * no address's sign */
#define LIST_MARK ((struct collision_mesh *)-(intptr_t)&collision_mesh_list)

struct collision_mesh *collision_mesh_alloc(void)
{
    struct collision_mesh *mesh = free_meshes;
    struct collision_mesh *first;

    if (mesh == NULL) {
        return NULL;
    }
    free_meshes = mesh->next;
    first = collision_mesh_list;
    mesh->next = first;
    if (first != NULL) {
        first->prev = mesh;
    }
    collision_mesh_list = mesh;
    mesh->prev = LIST_MARK;
    return mesh;
}

/* take mesh out of collision_mesh_list, and put it first in the free list */
static void mesh_release(struct collision_mesh *mesh)
{
    struct collision_mesh *next = mesh->next;
    struct collision_mesh *prev = mesh->prev;

    if (next != NULL) {
        next->prev = prev;
    }
    if (prev == LIST_MARK) {
        collision_mesh_list = next;
    } else {
        prev->next = next;
    }
    mesh->next = free_meshes;
    free_meshes = mesh;
}

void collision_mesh_free(struct collision_mesh *mesh)
{
    struct polygon *first = mesh->polygons;
    struct polygon *last = mesh->last;

    if (first != NULL && last != NULL) {
        last->next = free_polygons;
        free_polygons = first;
    }
    mesh->object = NULL;
    mesh_release(mesh);
}

Float vector_length_squared(Float x, Float y, Float z)
{
    return shz_mag_sqr3f(x, y, z);
}

Float mesh_point_distance2(NJS_POINT3 *from, NJS_POINT3 *to)
{
    return shz_vec3_distance_sqr(zam_load_vec3(from), zam_load_vec3(to));
}

Float mesh_point_distance2_across(NJS_POINT3 *from, NJS_POINT3 *to)
{
    return shz_mag_sqr3f(from->x - to->x, 0.0F, from->z - to->z);
}

/* one 8-byte store a bucket, by SH4ZAM, where mesh.src stores each long */
void collision_mesh_clear_buckets(void)
{
    shz_memset8(mesh_buckets, 0, sizeof(mesh_buckets));
}

struct polygon *polygon_alloc(Float z)
{
    Sint32 at = ((Sint32)z >> BUCKET_BITS) + BUCKETS / 2;
    struct bucket *bucket;
    struct polygon *polygon;
    struct polygon *rest;
    struct polygon *first;

    if (at < 0) {
        at = 0;
    }
    if (at > BUCKETS - 1) {
        at = BUCKETS - 1;
    }
    bucket = &mesh_buckets[at];
    polygon = free_polygons;
    rest = polygon->next;
    if (rest == NULL) {
        return NULL;
    }
    free_polygons = rest;
    first = bucket->first;
    polygon->next = first;
    if (first != NULL) {
        first->prev = polygon;
    } else {
        bucket->last = polygon;
    }
    bucket->first = polygon;
    polygon->prev = NULL;
    return polygon;
}

void collision_mesh_take_buckets(struct collision_mesh *mesh)
{
    struct bucket *bucket = mesh_buckets;
    struct bucket *end = mesh_buckets + BUCKETS;
    struct polygon *last = NULL;

    while (bucket < end && bucket->first == NULL) {
        bucket++;
    }
    if (bucket < end) {
        mesh->polygons = bucket->first;
        last = bucket->last;
        for (bucket++; bucket < end; bucket++) {
            if (bucket->first != NULL) {
                last->next = bucket->first;
                bucket->first->prev = last;
                last = bucket->last;
            }
        }
    } else {
        mesh->polygons = NULL;
    }
    mesh->last = last;
}

/* the side of the line from a to b that (x, z) lies on, over x and z. the
 * sign gives the side, and 0 is on the line. it is SH4ZAM's cross of (x, z)
 * less a with b less a. mesh.src's -a.x + x rounds as x - a.x, its sign of
 * a zero too. it takes the edge first, as mesh.src does */
ALWAYS_INLINE Float edge_side(const NJS_POINT3 *a, const NJS_POINT3 *b, Float x,
                              Float z)
{
    shz_vec2_t edge = shz_vec2_init(b->x - a->x, b->z - a->z);

    return shz_vec2_cross(shz_vec2_init(x - a->x, z - a->z), edge);
}

/* TRUE where (x, z) lies inside the polygon's three sides, not on one */
ALWAYS_INLINE Bool inside(const struct polygon *polygon, Float x, Float z)
{
    const NJS_POINT3 *v = polygon->vertex;
    Float side_01 = edge_side(&v[0], &v[1], x, z);
    Float side_12 = edge_side(&v[1], &v[2], x, z);

    if (!(side_01 * side_12 > 0.0F)) {
        return FALSE;
    }
    return side_12 * edge_side(&v[2], &v[0], x, z) > 0.0F;
}

/* (b - a) x (c - a) for the polygon's points a, b and c */
ALWAYS_INLINE shz_vec3_t triangle_normal(const struct polygon *polygon)
{
    const NJS_POINT3 *v = polygon->vertex;
    shz_vec3_t a = zam_load_vec3(&v[0]);

    return shz_vec3_cross(shz_vec3_sub(zam_load_vec3(&v[1]), a),
                          shz_vec3_sub(zam_load_vec3(&v[2]), a));
}

/* the y of the polygon's plane at pos's x and z, where n is its normal */
ALWAYS_INLINE Float plane_y(const struct polygon *polygon, shz_vec3_t n,
                            const NJS_POINT3 *pos)
{
    Float offset = -shz_vec3_dot(n, zam_load_vec3(&polygon->vertex[0]));

    return -shz_divf(pos->x * n.x + pos->z * n.z + offset, n.y);
}

/* record a winning candidate surface without normalizing or extracting angles;
 * finish_surface() normalizes and computes ang_z/ang_x once after the walk */
ALWAYS_INLINE void take_raw(struct surface *surface, Sint32 flags, Float level,
                            shz_vec3_t n)
{
    mesh_found = TRUE;
    surface->found = TRUE;
    surface->flags = flags;
    surface->level = level;
    zam_store_vec3(&surface->normal, n);
}

/* normalize the winning surface's normal and extract its slope angles once */
ALWAYS_INLINE void finish_surface(struct surface *surface)
{
    shz_vec3_t n = shz_vec3_normalize(zam_load_vec3(&surface->normal));

    zam_store_vec3(&surface->normal, n);
    surface->ang_z = (Angle)(-((Float)atan2(n.x, n.y) * ANGLE_PER_RADIAN));
    surface->ang_x = (Angle)(asinf(n.z) * ANGLE_PER_RADIAN);
}

/* fill surface as mesh.h describes a surface the search takes */
ALWAYS_INLINE void take(struct surface *surface, Sint32 flags, Float level,
                        shz_vec3_t n)
{
    take_raw(surface, flags, level, n);
    finish_surface(surface);
}

/* TRUE where the polygon is near pos, as MESH_MARGIN says */
ALWAYS_INLINE Bool polygon_near(const struct polygon *polygon,
                                const NJS_POINT3 *pos)
{
    Float reach = polygon->radius + MESH_MARGIN;
    Float x = polygon->center.x - pos->x;
    Float y;
    Float z;

    x = x * x;
    if (x > reach) {
        return FALSE;
    }
    y = polygon->center.y - pos->y;
    y = y * y + x;
    if (y > reach) {
        return FALSE;
    }
    z = polygon->center.z - pos->z;
    z = z * z + y;
    return !(z > reach);
}

/* test polygon against a floor query. a later level replaces a kept floor
 * by mesh.src's test, as its @bug tag says. that test reads n.y where the
 * point's y was meant, and leaves the kept level's difference signed */
static void test_floor(void *test_query, const struct polygon *polygon,
                       Sint32 flags)
{
    struct floor_query *query = test_query;
    shz_vec3_t n;
    Float level;

    if (!inside(polygon, query->pos.x, query->pos.z)) {
        return;
    }
    n = triangle_normal(polygon);
    if (!(n.y * n.y > EDGE_ON_Y2)) {
        return;
    }
    level = plane_y(polygon, n, &query->pos);
    if (query->floor.found &&
        !(query->floor.level - n.y > shz_fabsf(level - n.y))) {
        return;
    }
    take_raw(&query->floor, flags, level, n);
}

/* a level over the point's y replaces above when it is no higher, or above
 * has none; one at or under replaces below when it is higher, or below has
 * none */
ALWAYS_INLINE void test_heights_core(struct height_query *query,
                                     const struct polygon *polygon,
                                     Sint32 flags, Bool finish)
{
    struct surface *surface;
    shz_vec3_t n;
    Float level;

    if (!inside(polygon, query->pos.x, query->pos.z)) {
        return;
    }
    n = triangle_normal(polygon);
    if (!(n.y * n.y > EDGE_ON_Y2)) {
        return;
    }
    level = plane_y(polygon, n, &query->pos);
    if (level > query->pos.y) {
        surface = &query->above;
        if (surface->found && level > surface->level) {
            return;
        }
    } else {
        surface = &query->below;
        if (surface->found && !(level > surface->level)) {
            return;
        }
    }
    if (finish) {
        take(surface, flags, level, n);
    } else {
        take_raw(surface, flags, level, n);
    }
}

void mesh_test_heights(struct height_query *query,
                       const struct polygon *polygon, Sint32 flags)
{
    test_heights_core(query, polygon, flags, TRUE);
}

static void test_heights(void *query, const struct polygon *polygon,
                         Sint32 flags)
{
    test_heights_core(query, polygon, flags, FALSE);
}

/* the mesh in collision_mesh_list whose object is object, or null */
ALWAYS_INLINE struct collision_mesh *mesh_of(NJS_OBJECT *object)
{
    struct collision_mesh *mesh;

    for (mesh = collision_mesh_list; mesh != NULL; mesh = mesh->next) {
        if (mesh->object == object) {
            break;
        }
    }
    return mesh;
}

/* a polygon's test against a query, for the mesh's world flags */
typedef void test_fn(void *query, const struct polygon *polygon, Sint32 flags);

/* test each polygon near pos, from polygon on, until a center at or past
 * high. with back set, walk back instead, until a center before low. pos
 * points at the search's own copy of the query's point. the copy stays in
 * registers across the tests, as mesh.src keeps it in FR8 to FR10 */
ALWAYS_INLINE void walk(struct polygon *polygon, Bool back, Float low,
                        Float high, const NJS_POINT3 *pos, test_fn *test,
                        void *query, Sint32 flags)
{
    do {
        struct polygon *next;

        if (back ? low > polygon->center.z : !(high > polygon->center.z)) {
            return;
        }
        next = back ? polygon->prev : polygon->next;
        SHZ_PREFETCH(next);
        if (polygon_near(polygon, pos)) {
            test(query, polygon, flags);
        }
        polygon = next;
    } while (polygon != NULL);
}

/* keep the shipped skip's candidate order. it advances once more after
 * reaching the first center in the window, which can exhaust the list */
Bool polygon_find_floor(struct floor_query *query, NJS_OBJECT *object,
                        Uint32 flags)
{
    struct collision_mesh *mesh;
    struct polygon *polygon;
    NJS_POINT3 at;
    Float low;
    Float high;
    Float center;
    Bool before;

    query->floor.found = FALSE;
    mesh = mesh_of(object);
    if (mesh == NULL || mesh->polygons == NULL) {
        return FALSE;
    }
    mesh_found = FALSE;
    polygon = mesh->polygons;
    at = query->pos;
    low = at.z - mesh->span;
    high = at.z + mesh->span;
    center = polygon->center.z;
    if (low > center) {
        if (!(mesh->last->center.z > high)) {
            walk(mesh->last, TRUE, low, high, &at, test_floor, query,
                 mesh->flags);
            if (mesh_found) {
                finish_surface(&query->floor);
            }
            return mesh_found;
        }
        do {
            polygon = polygon->next;
            if (polygon == NULL) {
                return FALSE;
            }
            before = low > center;
            center = polygon->center.z;
        } while (before);
    }
    walk(polygon, FALSE, low, high, &at, test_floor, query, mesh->flags);
    if (mesh_found) {
        finish_surface(&query->floor);
    }
    return mesh_found;
}

Bool polygon_find_heights(struct height_query *query, NJS_OBJECT *object,
                          Uint32 flags)
{
    struct collision_mesh *mesh = mesh_of(object);

    if (mesh == NULL) {
        query->below.found = FALSE;
        query->above.found = FALSE;
        return FALSE;
    }
    return mesh_find_heights(query, mesh);
}

Bool mesh_find_heights(struct height_query *query, struct collision_mesh *mesh)
{
    struct polygon *polygon;
    NJS_POINT3 at;
    Float low;
    Float high;

    query->below.found = FALSE;
    query->above.found = FALSE;
    mesh_found = FALSE;
    polygon = mesh->polygons;
    at = query->pos;
    low = at.z - mesh->span;
    high = at.z + mesh->span;
    query->below.level = -LEVEL_START + at.y;
    query->above.level = LEVEL_START + at.y;
    if (polygon == NULL) {
        return FALSE;
    }
    if (low > polygon->center.z) {
        if (!(mesh->last->center.z > high)) {
            walk(mesh->last, TRUE, low, high, &at, test_heights, query,
                 mesh->flags);
            if (query->below.found) {
                finish_surface(&query->below);
            }
            if (query->above.found) {
                finish_surface(&query->above);
            }
            return mesh_found;
        }
        do {
            polygon = polygon->next;
        } while (low > polygon->center.z);
    }
    walk(polygon, FALSE, low, high, &at, test_heights, query, mesh->flags);
    if (query->below.found) {
        finish_surface(&query->below);
    }
    if (query->above.found) {
        finish_surface(&query->above);
    }
    return mesh_found;
}

/* transform the point in place by XMTRX: one FTRV of (point, 1) */
void matrix_calc_point(NJS_POINT3 *point)
{
    zam_store_vec3(point,
                   shz_xmtrx_transform_vec4(zam_load_vec4(point, 1.0F)).xyz);
}
