// Written with help of Claude; prompts in README "AI Usage".
// Charge aura: a soft glowing ring that fades in as the heavy shot charges.
uniform float charge;   // 0 = not charging, 1 = heavy shot ready
uniform float time;     // seconds, for the pulse
uniform vec2 rectMin;   // top-left of the aura sprite's frame in normalized texture coordinates
uniform vec2 rectSize;  // size of that frame in normalized texture coordinates

void main() {
    // 0..1 across the aura's quad, whatever part of the sprite sheet it uses
    vec2 local = (gl_TexCoord[0].xy - rectMin) / rectSize;
    float d = distance(local, vec2(0.5)) * 2.0;  // 0 at the center, 1 at the edge

    float ring = smoothstep(0.45, 0.75, d) * (1.0 - smoothstep(0.75, 1.0, d));
    float glow = 0.25 * (1.0 - smoothstep(0.0, 1.0, d));

    // pulse only once fully charged
    float full = step(0.999, charge);
    float pulse = 1.0 + full * 0.35 * sin(time * 8.0);

    float alpha = clamp((ring + glow) * charge * pulse, 0.0, 1.0);
    gl_FragColor = vec4(0.45, 0.7, 1.0, alpha);
}
