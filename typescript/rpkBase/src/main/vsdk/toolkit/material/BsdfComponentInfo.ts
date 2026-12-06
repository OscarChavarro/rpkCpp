import { ScatteringComponent } from "vitral/dist/vsdk/toolkit/environment/material/ScatteringComponent";

/**
Masks of VITRAL's ScatteringComponent that cover the reflection and the
transmission lobe at once, which ScatteringComponent does not name
*/
export class BsdfComponentInfo {
  public static readonly BSDF_DIFFUSE_COMPONENT =
    ScatteringComponent.REFLECTION_DIFFUSE | ScatteringComponent.TRANSMISSION_DIFFUSE;
  public static readonly BSDF_GLOSSY_COMPONENT =
    ScatteringComponent.REFLECTION_GLOSSY | ScatteringComponent.TRANSMISSION_GLOSSY;
  public static readonly BSDF_SPECULAR_COMPONENT =
    ScatteringComponent.REFLECTION_SPECULAR | ScatteringComponent.TRANSMISSION_SPECULAR;
  public static readonly BSDF_ALL_COMPONENTS =
    BsdfComponentInfo.BSDF_DIFFUSE_COMPONENT | BsdfComponentInfo.BSDF_GLOSSY_COMPONENT | BsdfComponentInfo.BSDF_SPECULAR_COMPONENT;

  /** Number of components in BSDF_ALL_COMPONENTS: component i has the mask 1 << i */
  public static readonly BSDF_COMPONENTS = 2 * ScatteringComponent.COMPONENTS_PER_LOBE;

  private constructor() {
  }
}
