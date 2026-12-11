/* util.h's helpers */
#include <mathf.h>
#include <ninja.h>
#include <sg_xpt.h>
#include <stdarg.h>
#include <string.h>

#include "camera/camera.h"
#include "collision/polygon.h"
#include "collision/world.h"
#include "draw/pose.h"
#include "main.h"
#include "stage/stage.h"
#include "system/task.h"
#include "system/util.h"

#define TREE_NODES 32

#ifdef NONMATCHING
/* the most siblings tree_find_node holds to come back to */
#define TREE_HELD 16
/* config/1st_read/kernel.txt places tree_find_node by its name, which GCC
 * would inline into tree_node_index, or clone */
__attribute__((noinline, noclone))
#endif
static NJS_OBJECT *tree_find_node(NJS_OBJECT *node, NJS_OBJECT *object,
                                  int *count);
static int tree_collect_nodes(NJS_OBJECT **nodes, int *count);

static Uint32 saved_attr_and;
static Uint32 saved_attr_or;
static Uint32 saved_control_3d;
static NJS_MATRIX tree_matrices[TREE_NODES];

Angle angle_approach(Angle from, Angle to, Angle step)
{
    Sint16 difference;

    from = (Uint16)from;
    to = (Uint16)to;
    difference = to - from;
    if (difference <= step && difference >= -step) {
        return to;
    }
    if (difference & 0x8000) {
        to = from - step;
    } else {
        to = from + step;
    }
    return (Uint16)to;
}

#ifdef NONMATCHING
#undef angle_difference
#undef angle_distance
#endif
/* @hack spelling: angle_difference expanded where angle_unwrap calls it
 * (EXTU.W and SUB at 0x8c058cf2 to 0x8c058cfc); called, angle_unwrap saves
 * R13, R14 and PR, and 30 of 30 words differ */
#pragma inline(angle_difference)

Angle angle_difference(Angle from, Angle to)
{
    Sint16 turn;

    from = (Uint16)from;
    to = (Uint16)to;
    turn = to - from;
    return turn;
}

Angle angle_distance(Angle from, Angle to)
{
    Uint16 distance;

    from = (Uint16)from;
    to = (Uint16)to;
    distance = to - from;
    if ((Sint16)distance < 0) {
        distance = -distance;
    }
    return distance;
}

Angle angle_unwrap(Angle from, Angle to)
{
    Angle difference;
    Angle unwrapped;

    difference = angle_difference(from, to);
    if (difference > 0) {
        unwrapped = to;
        while (from > unwrapped) {
            unwrapped += 0x10000;
        }
    } else if (difference < 0) {
        unwrapped = to;
        while (from < unwrapped) {
            unwrapped -= 0x10000;
        }
    } else {
        unwrapped = from;
    }
    return unwrapped;
}

int vector_angle(NJS_VECTOR *v1, NJS_VECTOR *v2, NJS_VECTOR *normal)
{
    NJS_VECTOR cross;
    int angle;

    angle = (int)(acosf(njInnerProduct(v1, v2)) * ANGLE_PER_RADIAN);
    njOuterProduct(v1, v2, &cross);
    if (normal != NULL && njInnerProduct(normal, &cross) < 0.0F) {
        angle = 0x10000 - angle;
    }
    return angle;
}

Bool draw_on_screen(struct task_work *work)
{
    NJS_POINT2 point;
    Float distance;
    Float margin;
    Float across;

    njPushMatrix(NULL);
    njProjectScreen(NULL, &work->pos, &point);
    njPopMatrix(1);
    distance = njDistanceP2P(&camera_work->pos, &work->pos);
#ifdef NONMATCHING
    /* keeps the value the tag below names: a margin of 0 */
    margin = 0.0F;
#endif
    /* @bug uninitialized: at distance 0, the BT at 0x8c058df4 skips the
     * division that sets margin. the FADD at 0x8c058e02 then reads FR4 as
     * njDistanceP2P left it, holding the squared distance, 0 */
    /* NOLINTNEXTLINE(clang-diagnostic-sometimes-uninitialized) */
    if (distance != 0.0F) {
        margin = 3000.0F / distance;
    }
#ifdef NONMATCHING
    /* x as port.h's window holds it, so that 16:9 widens the test */
    point.x = port_view_x(point.x);
#endif
    across = (point.x + margin) / (SCREEN_WIDTH + (2.0F * margin));
    if (across < 0.0F || across > 1.0F) {
        return FALSE;
    }
    if (SQUARE(SCREEN_MIDDLE_Y - point.y) < SQUARE(margin + SCREEN_MIDDLE_Y)) {
        return TRUE;
    }
    return FALSE;
}

void model_blend(NJS_MODEL *from, NJS_MODEL *to, NJS_MODEL *out, Float blend)
{
    int count;
    NJS_POINT3 *src;
    NJS_POINT3 *toward;
    NJS_POINT3 *dst;

    /* @hack spelling: the arguments through locals, which SHC keeps in a
     * frame of 16 bytes (ADD #-16,R15 at 0x8c058e52); passed straight, it
     * reserves 8, and 21 of 24 words differ */
    count = from->nbPoint;
    src = from->points;
    toward = to->points;
    dst = out->points;
    points_blend_sine(src, toward, dst, blend, count);
    model_calc_face_normals(out);
    model_calc_point_normals(out);
}

void points_blend(NJS_POINT3 *from, NJS_POINT3 *to, NJS_POINT3 *out,
                  Float blend, int count)
{
    Float keep;
    Uint32 floats;
    Float *src;
    Float *dst;
    Float *toward;

    dst = (Float *)out;
    keep = 1.0F - blend;
    src = (Float *)from;
    toward = (Float *)to;
    floats = count * 3;
    for (; floats > 0; floats--) {
        *dst = (keep * *src) + (*toward * blend);
        src++;
        toward++;
        dst++;
    }
}

void points_blend_sine(NJS_POINT3 *from, NJS_POINT3 *to, NJS_POINT3 *out,
                       Float blend, int count)
{
    Float keep;
    Uint32 floats;
    Float *dst;
    Float *src;
    Float *toward;

    dst = (Float *)out;
    src = (Float *)from;
    toward = (Float *)to;
    blend = njSin((Angle)(blend * 16384.0F));
    keep = 1.0F - blend;
    floats = count * 3;
    for (; floats > 0; floats--) {
        /* @hack spelling: toward stepped inside the product, which keeps to in
         * R12 and out in R14 (MOV R5,R12 at 0x8c058ec2, MOV R6,R14 at
         * 0x8c058ecc); stepped as a statement, the two trade and 5 of 47
         * words differ */
        *dst = (keep * *src) + (*toward++ * blend);
        src++;
        dst++;
    }
}

void points_blend_square(NJS_POINT3 *from, NJS_POINT3 *to, NJS_POINT3 *out,
                         Float blend, int count)
{
    Float keep;
    Uint32 floats;
    Float *src;
    Float *dst;
    Float *toward;

    src = (Float *)from;
    toward = (Float *)to;
    dst = (Float *)out;
    blend = blend * blend;
    keep = 1.0F - blend;
    floats = count * 3;
    for (; floats > 0; floats--) {
        *dst = (keep * *src) + (*toward * blend);
        src++;
        toward++;
        dst++;
    }
}

/* a strip's first word holds its length in these bits */
#define STRIP_LENGTH 0x3fff

#define CROSS(out, a, b)                                                       \
    ((out)->x = ((a)->y * (b)->z) - ((a)->z * (b)->y),                         \
     (out)->y = ((a)->z * (b)->x) - ((a)->x * (b)->z),                         \
     (out)->z = ((a)->x * (b)->y) - ((a)->y * (b)->x))

void model_calc_face_normals(NJS_MODEL *model)
{
    NJS_POINT3 *points = model->points;
    NJS_MESHSET *meshset = model->meshsets;
    int meshset_index;

    for (meshset_index = 0; model->nbMeshset > meshset_index;
         ++meshset, ++meshset_index) {
        NJS_VECTOR *normals = meshset->normals;
        Uint16 count = meshset->nbMesh;
        Sint16 *indices = meshset->meshes;

        switch (meshset->type_matId & NJD_MESHSET_MASK) {
        case NJD_MESHSET_3: {
            NJS_VECTOR edges[2];
            int polygon;

            for (polygon = 0; polygon < count; ++polygon) {
                Uint16 v0 = indices[polygon * 3];
                Uint16 v1 = indices[(polygon * 3) + 1];
                Uint16 v2 = indices[(polygon * 3) + 2];

                VECTOR_DIFF(&edges[0], &points[v1], &points[v0]);
                VECTOR_DIFF(&edges[1], &points[v2], &points[v0]);
                njUnitVector(&edges[0]);
                njUnitVector(&edges[1]);
                CROSS(&normals[polygon], &edges[0], &edges[1]);
            }
            /* @hack spelling: the block closed before its break, which has
             * the quad case copy normals and indices through R2 and R1
             * (0x8c05911a to 0x8c059120); with the break inside, they go
             * through R3 and R2 and 4 of 543 words differ */
        } break;
        case NJD_MESHSET_4: {
            NJS_VECTOR edges[2];
            int polygon;

            for (polygon = 0; polygon < count; ++polygon) {
                Uint16 v0 = indices[polygon * 4];
                Uint16 v1 = indices[(polygon * 4) + 1];
                Uint16 v3 = indices[(polygon * 4) + 3];

                VECTOR_DIFF(&edges[0], &points[v1], &points[v0]);
                VECTOR_DIFF(&edges[1], &points[v3], &points[v0]);
                njUnitVector(&edges[0]);
                njUnitVector(&edges[1]);
                CROSS(&normals[polygon], &edges[0], &edges[1]);
            }
            break;
        }
        case NJD_MESHSET_TRIMESH: {
            NJS_VECTOR edges[2];
            int strip;

            for (strip = 0; strip < count; ++strip) {
                Sint16 length = *indices++;
                int winding;
                Uint16 v0;
                Uint16 v1;
                Uint16 v2;
                int triangle;

                if (length & NJD_TRIMESH_END) {
                    winding = -1;
                } else {
                    winding = 0;
                }
                length &= STRIP_LENGTH;
                v0 = *indices++;
                v1 = *indices++;
                v2 = *indices++;
                /* each pass reads the next index ahead, so the last reads
                 * the word after the strip, which --indices below gives
                 * back */
                /* @bug logic: every strip stores its normals from the
                 * meshset's first (MOV.L @(32,R15),R5 at 0x8c059296), over
                 * the strips before it, where each strip's own are meant.
                 * model_calc_point_normals reads them back the same way, so
                 * a point of an earlier strip sums a later strip's normals */
                for (triangle = 0; triangle < length - 2; ++triangle) {
                    VECTOR_DIFF(&edges[0], &points[v1], &points[v0]);
                    VECTOR_DIFF(&edges[1], &points[v2], &points[v0]);
                    njUnitVector(&edges[0]);
                    njUnitVector(&edges[1]);
                    if (winding >= 0) {
                        CROSS(&normals[triangle], &edges[0], &edges[1]);
                    } else {
                        CROSS(&normals[triangle], &edges[1], &edges[0]);
                    }
                    winding = ~winding;
                    v0 = v1;
                    v1 = v2;
                    v2 = *indices++;
                }
                --indices;
            }
            break;
        }
        default:
            return;
        }
    }
}

#ifdef NONMATCHING
/* model_point_normals_once has stack room to count this many points. no
 * model the game passes model_calc_point_normals has more */
#define ONCE_POINTS 32

/* an index at or past points adds nothing, since model_calc_point_normals'
 * loop never reaches it */
static void point_add_normal(NJS_VECTOR *sums, Float *counts, Uint32 points,
                             Uint32 point, Float x, Float y, Float z)
{
    if (point < points) {
        counts[point] += 1.0F;
        sums[point].x += x;
        sums[point].y += y;
        sums[point].z += z;
    }
}

/* model_calc_point_normals' loop walks the strips once for each point, and
 * this walks them once. each point's sum starts at 0.0F and adds the same
 * face normals in the same order. a triangle adds once to each point it
 * names. so each sum and count is the same. the PC divides each sum by its
 * count, so each quotient is the same there. make dc scales the sums by the
 * count's reciprocal, by FSRRA. it zeroes every sum before it reads a strip.
 * so model->normals must overlap no meshset, strip or face normal, as in
 * every model the game passes. it returns TRUE once every point's normal is
 * written. it writes nothing and returns FALSE for a model past ONCE_POINTS
 * points or with polygons other than strips. no model the game passes has
 * either */
static Bool model_point_normals_once(NJS_MODEL *model)
{
    Uint32 points = model->nbPoint;
    NJS_VECTOR *sums = model->normals;
    NJS_MESHSET *meshset = model->meshsets;
    Float counts[ONCE_POINTS];
    Uint32 meshset_index;
    Uint32 point;

    if (points > ONCE_POINTS) {
        return FALSE;
    }
    for (meshset_index = 0; meshset_index < model->nbMeshset; ++meshset_index) {
        if ((meshset[meshset_index].type_matId & NJD_MESHSET_MASK) !=
            NJD_MESHSET_TRIMESH) {
            return FALSE;
        }
    }
    for (point = 0; point < points; ++point) {
        sums[point].x = sums[point].y = sums[point].z = 0.0F;
        counts[point] = 0.0F;
    }
    for (meshset_index = 0; meshset_index < model->nbMeshset;
         ++meshset, ++meshset_index) {
        NJS_VECTOR *normals = meshset->normals;
        Uint16 *indices = (Uint16 *)meshset->meshes;
        Uint32 strip;

        for (strip = 0; strip < meshset->nbMesh; ++strip) {
            int length = *indices++ & STRIP_LENGTH;
            int triangle;

            /* this side keeps the play of model_calc_face_normals' bug
             * tag: each strip reads its normals from the meshset's first */
            for (triangle = 0; triangle < length - 2; ++triangle) {
                Uint32 v0 = indices[triangle];
                Uint32 v1 = indices[triangle + 1];
                Uint32 v2 = indices[triangle + 2];
                Float x = normals[triangle].x;
                Float y = normals[triangle].y;
                Float z = normals[triangle].z;

                point_add_normal(sums, counts, points, v0, x, y, z);
                if (v1 != v0) {
                    point_add_normal(sums, counts, points, v1, x, y, z);
                }
                if (v2 != v0 && v2 != v1) {
                    point_add_normal(sums, counts, points, v2, x, y, z);
                }
            }
            /* a strip of fewer than 2 points still passes 2 indices, as in
             * model_calc_point_normals */
            indices += length < 2 ? 2 : length;
        }
    }
    for (point = 0; point < points; ++point) {
#ifdef DREAMCAST
        /* a count is a number of faces, a whole number from 0. so SH4ZAM's
         * shz_invf_fsrra, FSRRA of the count's square, gives its
         * reciprocal, within 2^-20 of 1 / count. a point no face names
         * keeps a count of 0, and its sums of 0 times the infinite
         * reciprocal give NaNs, as 0 / 0 does. the normals light the
         * model alone */
        Float inverse = shz_invf_fsrra(counts[point]);

        sums[point].x *= inverse;
        sums[point].y *= inverse;
        sums[point].z *= inverse;
#else
        sums[point].x /= counts[point];
        sums[point].y /= counts[point];
        sums[point].z /= counts[point];
#endif
    }
    return TRUE;
}
#endif

void model_calc_point_normals(NJS_MODEL *model)
{
    Uint32 points = model->nbPoint;
    NJS_VECTOR *point_normals = model->normals;
    Uint32 point;

#ifdef NONMATCHING
    if (model_point_normals_once(model)) {
        return;
    }
#endif
    for (point = 0; point < points; ++point) {
        NJS_VECTOR *normal = &point_normals[point];
        NJS_MESHSET *meshset;
        Uint32 meshset_index;
        Float count;

        /* @hack spelling: the zero stored through the array's entry, which
         * keeps 0 in R7 and the entry's address in R14 (MOV #0,R7 at
         * 0x8c05944a, 0x8c059464 to 0x8c05947c); through normal, the two
         * trade and 36 of 312 words differ */
        point_normals[point].x = point_normals[point].y =
            point_normals[point].z = 0.0F;
        meshset = model->meshsets;
        count = 0.0F;
        /* @hack spelling: meshset_index = meshset_index + 1, which keeps
         * the strip loop's triangle in R8 and v0 in R9 (MOV R7,R8 at
         * 0x8c059602, MOV.W @R5+,R9 at 0x8c05960e). as ++meshset_index, the
         * two trade and 7 of 312 words differ */
        for (meshset_index = 0; model->nbMeshset > meshset_index;
             ++meshset, meshset_index = meshset_index + 1) {
            NJS_VECTOR *normals = meshset->normals;
            Uint16 meshes = meshset->nbMesh;
            Sint16 *indices = meshset->meshes;

            switch (meshset->type_matId & NJD_MESHSET_MASK) {
            case NJD_MESHSET_3: {
                Uint32 polygon;

                for (polygon = 0; polygon < meshes; ++polygon) {
                    Uint16 v0 = indices[polygon * 3];
                    Uint16 v1 = indices[(polygon * 3) + 1];
                    Uint16 v2 = indices[(polygon * 3) + 2];

                    if (point == v0 || point == v1 || point == v2) {
                        count += 1.0F;
                        normal->x += normals[polygon].x;
                        normal->y += normals[polygon].y;
                        normal->z += normals[polygon].z;
                    }
                }
                /* @hack spelling: the block closed before its break, which has
                 * the quad case start polygon at 0 in R2 and meshes in R1
                 * (0x8c059560, 0x8c059564); with the break inside, they take
                 * R3 and R2 and 7 of 312 words differ */
            } break;
            case NJD_MESHSET_4: {
                Uint32 polygon;

                for (polygon = 0; polygon < meshes; ++polygon) {
                    Uint16 v0 = indices[polygon * 4];
                    Uint16 v1 = indices[(polygon * 4) + 1];
                    Uint16 v2 = indices[(polygon * 4) + 2];
                    Uint16 v3 = indices[(polygon * 4) + 3];

                    if (point == v0 || point == v1 || point == v2 ||
                        point == v3) {
                        count += 1.0F;
                        normal->x += normals[polygon].x;
                        normal->y += normals[polygon].y;
                        normal->z += normals[polygon].z;
                    }
                }
                /* @hack spelling: the block closed before its break, which has
                 * the strip case start strip at 0 in R1 and meshes in R2
                 * (0x8c0595f6, 0x8c0595f8); with the break inside, they take
                 * R2 and R3 and 3 of 312 words differ */
            } break;
            case NJD_MESHSET_TRIMESH: {
                Uint32 strip;

                for (strip = 0; strip < meshes; ++strip) {
                    Sint16 length = *indices++;
                    Uint16 v0;
                    Uint16 v1;
                    Uint16 v2;
                    int triangle;

                    length &= STRIP_LENGTH;
                    v0 = *indices++;
                    v1 = *indices++;
                    v2 = *indices++;
                    for (triangle = 0; triangle < length - 2; ++triangle) {
                        if (point == v0 || point == v1 || point == v2) {
                            count += 1.0F;
                            normal->x += normals[triangle].x;
                            normal->y += normals[triangle].y;
                            normal->z += normals[triangle].z;
                        }
                        v0 = v1;
                        v1 = v2;
                        v2 = *indices++;
                    }
                    --indices;
                }
                break;
            }
            default:
                return;
            }
        }
        /* @hack spelling: the division through the array's entry, which forms
         * the entry's address again, in R5 (0x8c05968c to 0x8c05969a);
         * through normal, SHC uses R14's, the function runs 14 bytes
         * shorter, and 53 of 312 words differ */
        point_normals[point].x /= count;
        point_normals[point].y /= count;
        point_normals[point].z /= count;
    }
}

int tree_node_index(NJS_OBJECT *root, NJS_OBJECT *object)
{
    int count = 0;
    /* @hack spelling: root through node, which SHC stores to a frame slot
     * it never reads (MOV.L R4,@(4,R15) at 0x8c059708); passed straight,
     * the frame is 4 bytes smaller and 16 of 19 words differ */
    NJS_OBJECT *node = root;
    NJS_OBJECT *found;

    found = tree_find_node(node, object, &count);
    if (found == NULL) {
        return -1;
    }
    return count;
}
#ifdef NONMATCHING

/* tree_find_node as a walk that calls itself for each child's tree. GCC
 * otherwise expands the recursive child walk at each call */
static __attribute__((noinline)) NJS_OBJECT *
tree_walk_node(NJS_OBJECT *node, NJS_OBJECT *object, int *count)
{
    while (node != object) {
        (*count)++;
        if (node->child != NULL &&
            tree_walk_node(node->child, object, count) == object) {
            return object;
        }
        if (node->sibling == NULL) {
            return NULL;
        }
        node = node->sibling;
    }
    return object;
}
#endif

/* object when the walk from node reaches it, and null otherwise. the walk
 * takes each node, then its child's tree, then its next sibling's. *count
 * gains 1 for each node the walk passes before object */
static NJS_OBJECT *tree_find_node(NJS_OBJECT *node, NJS_OBJECT *object,
                                  int *count)
{
#ifdef NONMATCHING
    /* this side walks in a loop, in the walk's order, and keeps the count
     * in a local. it holds the sibling of each node whose child it takes,
     * and comes back to the latest where a node has no sibling. a tree that
     * would hold more than TREE_HELD at once takes tree_walk_node's walk
     * from the start */
    NJS_OBJECT *held[TREE_HELD];
    NJS_OBJECT **top = held;
    NJS_OBJECT *root = node;
    int passed = *count;

    while (node != object) {
        NJS_OBJECT *child = node->child;
        NJS_OBJECT *next = node->sibling;

        passed++;
        if (child != NULL) {
            if (next != NULL) {
                if (top == &held[TREE_HELD]) {
                    return tree_walk_node(root, object, count);
                }
                *top++ = next;
            }
            next = child;
        } else if (next == NULL) {
            if (top == held) {
                object = NULL;
                break;
            }
            next = *--top;
        }
        node = next;
    }
    *count = passed;
    return object;
#else
    NJS_OBJECT *next;

    if (node == object) {
        return object;
    }
    (*count)++;
    /* @hack spelling: each recursive result through next, which copies R0
     * to R4 for the test (MOV R0,R4 at 0x8c05974a, 0x8c05975c); compared
     * in place, the copies go and 22 of 38 words differ */
    if ((next = node->child) != NULL) {
        next = tree_find_node(next, object, count);
        if (next == object) {
            return object;
        }
    }
    if ((next = node->sibling) != NULL) {
        next = tree_find_node(next, object, count);
        if (next == object) {
            return object;
        }
    }
    return NULL;
#endif
}

Float float_wrap(Float value, Float period)
{
    if (period == 0.0F) {
        return 0.0F;
    }
    return value - (floorf(value / period) * period);
}

int tree_list_nodes(NJS_OBJECT *root, NJS_OBJECT **nodes)
{
    int count = 0;

    if (nodes) {
        nodes[count] = root;
    }
    return tree_collect_nodes(nodes, &count);
}

/* list the walk from the node at nodes[*count] into the entries after it,
 * and return the new *count. each node goes into nodes when the walk
 * reaches it, and the walk reads it back from there */
static int tree_collect_nodes(NJS_OBJECT **nodes, int *count)
{
    NJS_OBJECT *node = nodes[*count];
    NJS_OBJECT *next;

    (*count)++;
    next = node->child;
    if (next != NULL) {
        if (nodes) {
            nodes[*count] = next;
        }
        tree_collect_nodes(nodes, count);
    }
    next = node->sibling;
    if (next != NULL) {
        if (nodes) {
            nodes[*count] = next;
        }
        tree_collect_nodes(nodes, count);
    }
    return *count;
}

void vector_get_angles(const NJS_VECTOR *dir, const NJS_VECTOR *from,
                       Angle angles[3])
{
    Float across = njSqrt((dir->x * dir->x) + (dir->z * dir->z));

    angles[1] = (int)(atan2f(dir->x, -dir->z) * ANGLE_PER_RADIAN);
    angles[2] = (int)(atan2f(-dir->y, across) * ANGLE_PER_RADIAN);
    if (from != NULL) {
        Float from_across = njSqrt((from->x * from->x) + (from->z * from->z));

        angles[1] -= (int)(atan2f(from->x, -from->z) * ANGLE_PER_RADIAN);
        angles[2] -= (int)(atan2f(-from->y, from_across) * ANGLE_PER_RADIAN);
    }
}

void draw_attr_save(void)
{
    saved_attr_and = _nj_constant_attr_and_;
    saved_attr_or = _nj_constant_attr_or_;
}

void draw_attr_restore(void)
{
    _nj_constant_attr_and_ = saved_attr_and;
    _nj_constant_attr_or_ = saved_attr_or;
}

void draw_attr_set(Uint32 and_attr, Uint32 or_attr)
{
    _nj_constant_attr_and_ |= and_attr;
    _nj_constant_attr_or_ |= or_attr;
}

void draw_attr_clear(Uint32 and_attr, Uint32 or_attr)
{
    _nj_constant_attr_and_ &= ~and_attr;
    _nj_constant_attr_or_ &= ~or_attr;
}

void draw_control_save(void)
{
    saved_control_3d = _nj_control_3d_flag_;
}

void draw_control_restore(void)
{
    _nj_control_3d_flag_ = saved_control_3d;
}

void draw_control_set(Uint32 flags)
{
    _nj_control_3d_flag_ |= flags;
}

void draw_control_clear(Uint32 flags)
{
    _nj_control_3d_flag_ &= ~flags;
}

Bool world_sweep_all_hit(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                         Float radius)
{
    return world_sweep_ball(pos, speed, ang, 0, radius) != 0;
}

Bool world_sweep_ball_hit(NJS_POINT3 *pos, NJS_VECTOR *speed,
                          struct angles *ang, int skip, Float radius)
{
    return world_sweep_ball(pos, speed, ang, skip, radius) != 0;
}

int world_sweep_all(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                    Float radius)
{
    return world_sweep_ball(pos, speed, ang, 0, radius);
}

int world_sweep_ball(NJS_POINT3 *pos, NJS_VECTOR *speed, struct angles *ang,
                     int skip, Float radius)
{
    struct polygon_ball hit;
    struct polygon_ball *contact;
    struct polygon_ball best;
    struct angles offset;
    struct world_object *objects;
    struct task *owner;
    struct task_force *force;
    Uint16 i;
    int result;
    Angle slope_x;
    Angle slope_z;
    Angle flipped_x;
    Angle flipped_z;
    int gap_x;
    int gap_z;
    Float nearest;
    Float distance;

    result = 0;
    objects = world_objects;
    contact = &hit;
    offset.x = 0;
    offset.y = 0;
    offset.z = 0;
    if (ang == NULL) {
        contact->normal.x = 0.0F;
        contact->normal.y = 1.0F;
        contact->normal.z = 0.0F;
    } else {
        /* @hack spelling: up and unit_y in a scope of their own, which gives
         * them turn's and moved's frame slots, R15+64 and R15+52 (ADD #64,R6
         * and ADD #52,R5 at 0x8c059aca and 0x8c059ac8). declared with the
         * function's locals, they take slots of their own, the frame grows
         * from 352 bytes (MOV.W at 0x8c059a1a) to 376, and 10 of 380 words
         * differ */
        NJS_VECTOR up;
        NJS_VECTOR unit_y;

        unit_y.x = 0.0F;
        unit_y.y = 1.0F;
        unit_y.z = 0.0F;
#ifdef NONMATCHING
        zam_vec3_turn_yxz(ang->x, ang->y, ang->z, &unit_y, &up);
#else
        njPushMatrix(&_unit_matrix_);
        TURN(njRotateZ, ang->z);
        TURN(njRotateX, ang->x);
        TURN(njRotateY, ang->y);
        njCalcVector(NULL, &unit_y, &up);
        njPopMatrix(1);
#endif
        contact->normal = up;
    }
    contact->pos = *pos;
    contact->radius = radius;
    contact->speed = *speed;
    polygon_collect_near(contact);
    for (i = 0; i < world_count; i++) {
        struct angles turn;
        NJS_VECTOR moved;

        if (objects[i].flags & skip) {
            continue;
        }
        if (polygon_sweep(contact, objects[i].object, objects[i].flags)) {
            if (ang != NULL && contact->hit.normal.y < 0.0F) {
                slope_x =
                    (Angle)(asinf(contact->hit.normal.z) * ANGLE_PER_RADIAN);
                slope_z =
                    -(Angle)(asinf(contact->hit.normal.x) * ANGLE_PER_RADIAN);
                flipped_x = (Uint16)(0x8000 - slope_x);
                flipped_z = (Uint16)(0x8000 - slope_z);
                gap_x = angle_distance(ang->x, flipped_x);
                gap_z = angle_distance(ang->z, flipped_z);
                if (gap_x < gap_z) {
                    contact->hit.ang_x = flipped_x;
                    contact->hit.ang_z = slope_z;
                } else {
                    contact->hit.ang_x = slope_x;
                    contact->hit.ang_z = flipped_z;
                }
            }
            owner = objects[i].owner;
            /* @bug uninitialized: for an object with an owner but no force,
             * the BT at 0x8c059bc6 skips every store to turn. turn keeps
             * what its frame slot held: an earlier hit's turn, or before
             * any, up's floats when ang isn't null. when the hit is the
             * nearest, offset takes that (0x8c059c8a to 0x8c059c98,
             * 0x8c059cb6 to 0x8c059cc2), and ang adds offset */
#ifdef NONMATCHING
            /* repairs the unset turn the tag names: an owner without a
             * force turns nothing, as an object without an owner does */
            turn.x = 0;
            turn.y = 0;
            turn.z = 0;
#endif
            if (owner != NULL) {
                force = owner->force;
                if (force != NULL) {
                    VECTOR_ADD(&contact->hit.pos, &force->speed);
                    turn = force->turn;
                }
            } else {
                turn.x = 0;
                turn.y = 0;
                turn.z = 0;
            }
            moved.x = contact->hit.pos.x - pos->x;
            moved.y = contact->hit.pos.y - pos->y;
            moved.z = contact->hit.pos.z - pos->z;
            if (result == 0) {
                best = hit;
                nearest = njScalor(&moved);
                offset = turn;
            } else {
                distance = njScalor(&moved);
                if (nearest > distance) {
                    best = hit;
                    nearest = distance;
                    offset = turn;
                }
            }
            if (njInnerProduct(&contact->hit.normal, &world_gravity) > -0.5F) {
                result |= HIT_WALL;
            } else {
                result |= HIT_GROUND;
            }
        }
    }
    if (result != 0) {
        contact = &best;
        *pos = contact->hit.pos;
        *speed = contact->hit.speed;
        if (ang != NULL) {
            ang->x = contact->hit.ang_x + offset.x;
            ang->y += offset.y;
            ang->z = contact->hit.ang_z + offset.z;
        }
    }
    return result;
}

void evalflags_set_all(NJS_OBJECT **objects, Uint32 flags)
{
    while (*objects != NULL) {
        (*objects)->evalflags |= flags;
        objects++;
    }
}

void evalflags_clear_all(NJS_OBJECT **objects, Uint32 flags)
{
    while (*objects != NULL) {
        (*objects)->evalflags &= ~flags;
        objects++;
    }
}

/* store object's matrix at *matrices, and its descendants' after it, in
 * walk order. a node's matrix is its parent's, translated, turned and
 * scaled by the node's pos, ang and scl. *matrices moves past each. the
 * result is object's next sibling, for the caller to take next */
static NJS_OBJECT *tree_calc_node(NJS_MATRIX **matrices, NJS_OBJECT *object,
                                  NJS_MATRIX *parent)
{
    NJS_MATRIX matrix;
    NJS_OBJECT *child;

    njSetMatrix(&matrix, parent);
    njTranslate(&matrix, object->pos[0], object->pos[1], object->pos[2]);
    TURN_MATRIX(njRotateZ, &matrix, object->ang[2]);
    TURN_MATRIX(njRotateY, &matrix, object->ang[1]);
    TURN_MATRIX(njRotateX, &matrix, object->ang[0]);
    njScaleV(&matrix, (NJS_VECTOR *)object->scl);
    njSetMatrix(*matrices, &matrix);
    (*matrices)++;
    child = object->child;
    while (child != NULL) {
        child = tree_calc_node(matrices, child, &matrix);
    }
    return object->sibling;
}

NJS_MATRIX *tree_calc_matrices(NJS_MATRIX *base, NJS_OBJECT *object, int index)
{
    NJS_MATRIX *matrices;
    NJS_MATRIX matrix;

    if (base == NULL) {
        njGetMatrix(&matrix);
    } else {
        njSetMatrix(&matrix, base);
    }
    matrices = tree_matrices;
    tree_calc_node(&matrices, object, &matrix);
    return &tree_matrices[index];
}

void tree_get_matrix(NJS_MATRIX *out, int index)
{
    njSetMatrix(out, &tree_matrices[index]);
}

void sprite_init(NJS_SPRITE *sprite, NJS_TEXLIST *texlist, NJS_TEXANIM *texanim)
{
    sprite->tlist = texlist;
    sprite->tanim = texanim;
    sprite->ang = 0;
    sprite->sx = 1.0F;
    sprite->sy = 1.0F;
    sprite->p.x = 0.0F;
    sprite->p.y = 0.0F;
    sprite->p.z = 0.0F;
}

/* write value's digits back from end, a single 0 for 0, and return the
 * first. format_hex and format_hex_upper write hex digits */
static char *format_decimal(char *end, Uint32 value)
{
    do {
        *--end = (char)((value % 10) + '0');
        value /= 10;
    } while (value != 0);
    return end;
}

static char *format_hex(char *end, Uint32 value)
{
    do {
        int digit = value & 15;

        *--end = (char)(digit + (digit < 10 ? '0' : 'a' - 10));
        value >>= 4;
    } while (value != 0);
    return end;
}

static char *format_hex_upper(char *end, Uint32 value)
{
    do {
        int digit = value & 15;

        *--end = (char)(digit + (digit < 10 ? '0' : 'A' - 10));
        value >>= 4;
    } while (value != 0);
    return end;
}

int string_vformat(char *buffer, const char *format, va_list args)
{
    char *out;
    char *field;
    char *end;
    int ch;
    int sign;
    Bool zero;
    int width;
    Bool left;
    int length;
    int pad;
    int value;
    char text[64];

    out = buffer;
    end = &text[sizeof(text) - 1];
    *end = '\0';
    /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
    while ((ch = *format++) != 0) {
        if (ch == '%') {
            width = 0;
            left = FALSE;
            sign = 0;
            zero = FALSE;
        flag:
            /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
            ch = *format++;
            if (ch == '-') {
                left = TRUE;
                goto flag;
            } else if (ch == '+') {
                sign = 1;
                goto flag;
            } else if (ch == '0') {
                zero = TRUE;
                goto flag;
            }
            while (ch >= '0' && ch <= '9') {
                width = (width * 10) + ch - '0';
                /* NOLINTNEXTLINE(bugprone-signed-char-misuse) */
                ch = *format++;
            }
            switch (ch) {
            case 's':
                field = va_arg(args, char *);
                break;
            case 'c':
                field = end;
                *--field = va_arg(args, int);
                break;
            case 'u':
                field = format_decimal(end, va_arg(args, Uint32));
                if (zero) {
                    while (field > end - width + sign) {
                        *--field = '0';
                    }
                }
                if (sign) {
                    *--field = '+';
                }
                break;
            case 'd':
                value = va_arg(args, int);
                if (value >= 0) {
                    field = format_decimal(end, value);
                } else {
                    sign = 1;
                    field = format_decimal(end, -value);
                }
                if (zero) {
                    while (field > end - width + sign) {
                        *--field = '0';
                    }
                }
                if (sign) {
                    *--field = value < 0 ? '-' : '+';
                }
                break;
            case 'x':
                field = format_hex(end, va_arg(args, Uint32));
                if (zero) {
                    while (field > end - width + sign) {
                        *--field = '0';
                    }
                }
                break;
            case 'X':
                field = format_hex_upper(end, va_arg(args, Uint32));
                if (zero) {
                    while (field > end - width + sign) {
                        *--field = '0';
                    }
                }
                break;
            default:
                (void)va_arg(args, int);
                field = end;
                break;
            }
            length = strlen(field);
            pad = width - length;
            if (left) {
                strcpy(out, field);
                out += length;
                while (pad > 0) {
                    *out++ = ' ';
                    pad--;
                }
            } else {
                while (pad > 0) {
                    *out++ = ' ';
                    pad--;
                }
                strcpy(out, field);
                out += length;
            }
        } else {
            *out++ = ch;
        }
    }
    *out = '\0';
    return out - buffer;
}

int string_format(char *buffer, const char *format, ...)
{
    va_list args;
    int length;

    va_start(args, format);
    length = string_vformat(buffer, format, args);
    va_end(args);
    return length;
}

Float float_approach(Float from, Float to, Float step)
{
    Float result;

    /* @hack spelling: one return, of result, which has SHC copy step
     * through FR3 and build result in FR6 (0x8c05a2fc to 0x8c05a300); with
     * a return in each branch, SHC subtracts in place and 20 of 21 words
     * differ */
    if (from > to) {
        result = from - step;
        if (to > result) {
            result = to;
        }
    } else if (to > from) {
        result = from + step;
        if (result > to) {
            result = to;
        }
    } else {
        result = from;
    }
    return result;
}

void model_weld(NJS_OBJECT *object, NJS_MOTION *motion, Float frame,
                struct model_weld *welds)
{
    NJS_ACTION action;
    NJS_OBJECT *nodes[64];
    NJS_OBJECT *object_a;
    NJS_OBJECT *object_b;
    NJS_MATRIX *matrix_a;
    NJS_POINT3 *points_a;
    NJS_VECTOR *normals_a;
    NJS_POINT3 *points_b;
    NJS_VECTOR *normals_b;
    /* @hack type: i a Sint32, which keeps pose_get_matrix's address in R9
     * and object_b in R10 (0x8c05a362, MOV.L @(R0,R12),R10 at 0x8c05a372);
     * as Uint32, the two trade and 85 of 135 words differ */
    Sint32 i;
    Uint32 count;
    int index_a;
    int index_b;

    action.object = object;
    action.motion = motion;
    count = tree_list_nodes(object, nodes);
    pose_action(&_unit_matrix_, &action, frame, count, NULL);
    while (welds->count != 0) {
        object_a = nodes[welds->node_a];
        object_b = nodes[welds->node_b];
        njPushMatrix(NULL);
        pose_get_matrix(welds->node_a, NULL);
        matrix_a = _nj_current_matrix_ptr_;
        points_a = object_a->model->points;
        normals_a = object_a->model->normals;
        njPushMatrix(NULL);
        pose_get_matrix(welds->node_b, NULL);
        points_b = object_b->model->points;
        normals_b = object_b->model->normals;
#ifdef NONMATCHING
#ifdef DREAMCAST
        /* faster: bone matrices are rigid, so invert XMTRX by transposing its
         * rotation block and transform vertices with inline FTRV calls */
        shz_xmtrx_invert_rigid();
        shz_xmtrx_apply_4x4((const shz_mat4x4_t *)matrix_a);
        for (i = 0; i < welds->count; i++) {
            index_a = welds->pairs[i * 2];
            index_b = welds->pairs[(i * 2) + 1];
            zam_store_vec3(
                &points_b[index_b],
                shz_xmtrx_transform_point3(zam_load_vec3(&points_a[index_a])));
            zam_store_vec3(
                &normals_b[index_b],
                shz_xmtrx_transform_vec3(zam_load_vec3(&normals_a[index_a])));
        }
#else
        njInvertMatrix(NULL);
        njMultiMatrix(NULL, matrix_a);
        for (i = 0; i < welds->count; i++) {
            index_a = welds->pairs[i * 2];
            index_b = welds->pairs[(i * 2) + 1];
            njCalcPoint(NULL, &points_a[index_a], &points_b[index_b]);
            njCalcVector(NULL, &normals_a[index_a], &normals_b[index_b]);
        }
#endif
#else
        njInvertMatrix(NULL);
        njMultiMatrix(NULL, matrix_a);
        for (i = 0; i < welds->count; i++) {
            index_a = welds->pairs[i * 2];
            index_b = welds->pairs[(i * 2) + 1];
            njCalcPoint(NULL, &points_a[index_a], &points_b[index_b]);
            njCalcVector(NULL, &normals_a[index_a], &normals_b[index_b]);
        }
#endif
        njPopMatrix(2);
        welds++;
    }
}
