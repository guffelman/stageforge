struct Lamp {
    vec4 position;
    vec4 color;
    vec4 direction;
    vec4 cone;
    vec4 falloff;
};

struct LightState {
    vec4 ground[4];
    vec4 actor;
    vec4 fogColor;
    float fogStart;
    float fogEnd;
    float cloudShadow;
    float unused;
    vec4 shine;
    Lamp lamps[8];
};
