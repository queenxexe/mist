float LinearEyeDepth(vec2 far, float z) {
    return 1.0 / (far.x * z + far.y);
}