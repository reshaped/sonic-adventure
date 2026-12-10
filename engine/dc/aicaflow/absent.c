/* what an AICAFLOW build compiles in place of each source of the SDK's
 * sound library (config/dreamcast.mk's DC_ABSENT): nothing. AICAflow has the
 * sound processor (aicaflow_sound.h), nothing calls the library, and its
 * code and buffers would only take the main executable's memory */
