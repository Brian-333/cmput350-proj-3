// Damage flash: tints the sprite towards a bright red while keeping its transparency, so only
// the sprite's shape lights up. The health system switches a sprite to this shader on and off
// every few frames while it is hurt, which makes it flash.
uniform sampler2D texture;

const vec3 kFlashColor = vec3(1.0, 0.3, 0.3);
const float kFlashStrength = 0.75;

void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    gl_FragColor = vec4(mix(pixel.rgb, kFlashColor, kFlashStrength), pixel.a);
}
