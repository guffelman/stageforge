int samplesIn(vec2 part, float share, float turn) {
    int samples = int(up.w);
    int first = int(turn * float(samples));
    int kept = 0;
    for (int at = 0; at < samples; ++at) {
        if (isInPart(part, (float(at) + share) / float(samples))) {
            kept |= 1 << ((first + at) % samples);
        }
    }
    return kept;
}

int stepSamples(vec2 part) {
    return samplesIn(part, stepNoise(gl_FragCoord.xy), stepNoise(gl_FragCoord.yx + 31.0));
}

int leafSamples(float alpha, vec2 uv) {
    return samplesIn(vec2(0.0, alpha), leafNoise(gl_FragCoord.xy, uv), leafNoise(gl_FragCoord.yx + 31.0, uv.yx + 0.5));
}
