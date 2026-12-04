#version 450
// a traced picture's pixel, with the depth of the camera ray's hit as 1/z, so
// that the batches drawn after it are depth-tested against the traced surfaces.
// the depth is the traced picture's, which may be a share of the target's size
layout(set = 0, binding = 0, rgba8) uniform readonly image2D shown;
layout(set = 0, binding = 1, r32f) uniform readonly image2D depth;
layout(push_constant) uniform Copy {
    vec2 jitter;
} copy;
layout(location = 0) out vec4 color;

void main()
{
    ivec2 pixel = ivec2(gl_FragCoord.xy);
    ivec2 dsize = imageSize(depth);
    vec2 share = vec2(dsize) / vec2(imageSize(shown));
    // match taa.comp's jittered trace-grid mapping so rasterized overlays
    // depth-test against the exact same silhouette sample at reduced scale
    ivec2 nearest = clamp(ivec2(floor(gl_FragCoord.xy * share - copy.jitter)), ivec2(0), dsize - 1);
    float z = imageLoad(depth, nearest).r;

    color = imageLoad(shown, pixel);
    gl_FragDepth = z > 0.0 ? clamp(1.0 / z, 0.0, 1.0) : 0.0;
}
