layout(push_constant) uniform Draw {
    uint materialIndex;
    uint firstBone;
    uint skinned;
    uint ground;
    uint isActor;
    float seconds;
    vec2 viewCorner;
    vec2 viewSize;
};
