# OpenGL Implementation of A Multiple-Scattering Microfacet Model for Real-Time Image Based Lighting, Carmelo J. Fdez-Agüera

original paper: https://jcgt.org/published/0008/01/03/

![SS_vs_MS](img/test.png)

Left Column (Environment Map / IBL)
- Left Half: Single Scattering
- Right Half: Multiple Scattering
- Performance

Right Column (White Furnace Test)
- Left Half: Single Scattering
- Right Half: Multiple Scattering
- Performance
- Tonemapping and Gamma Correction not applied

Material Properties
- Roughness: Increases from top to bottom (0.0 - 1.0)
- Metalness: Decreases from left to right (1.0 - 0.0)
- Albedo: (1.0, 1.0, 1.0)
- F0:
  ```glsl
  vec3 F0 = vec3(0.04);
  F0 = mix(F0, ALBEDO, METALLIC);
  ```

## Dependencies
- [Bolero](https://github.com/KaindraDjoemena/Bolero)
