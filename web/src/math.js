export const clamp = (v, lo, hi) => (v < lo ? lo : v > hi ? hi : v)

/** Wrap an angle in degrees to [-180, 180). */
export const wrap180 = (deg) => ((((deg + 180) % 360) + 360) % 360) - 180

export const smoothstep = (u) => u * u * (3 - 2 * u)

export const DEG = Math.PI / 180
