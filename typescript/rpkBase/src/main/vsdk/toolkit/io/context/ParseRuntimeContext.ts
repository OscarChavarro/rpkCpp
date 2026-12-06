import { MgfMaterialDefinition } from "../mgfBuilder/MgfMaterialDefinition";
import { ColorContext } from "./ColorContext";
import { ColorRegistryContext } from "./ColorRegistryContext";
import { GeometryAssemblyContext } from "./GeometryAssemblyContext";
import { MaterialRegistryContext } from "./MaterialRegistryContext";
import { MaterialSelectionContext } from "./MaterialSelectionContext";
import { ObjectScopeContext } from "./ObjectScopeContext";
import { ParseContext } from "./ParseContext";
import { ParseOptionsContext } from "./ParseOptionsContext";
import { ReaderContext } from "./ReaderContext";
import { ReaderDispatchContext } from "./ReaderDispatchContext";
import { TransformScopeContext } from "./TransformScopeContext";
import { TransformStackContext } from "./TransformStackContext";
import { VertexContext } from "./VertexContext";
import { VertexRegistryContext } from "./VertexRegistryContext";

export class ParseRuntimeContext extends ParseContext {
  public parserConfig: ParseOptionsContext;
  public readerStackState: ReaderDispatchContext;
  public geometryBuildState: GeometryAssemblyContext;
  public materialState: MaterialSelectionContext;
  public colorRepository: ColorRegistryContext;
  public materialRepository: MaterialRegistryContext;
  public vertexRepository: VertexRegistryContext;
  public objectHierarchyState: ObjectScopeContext;
  public transformStack: TransformScopeContext;

  public singleSided: boolean;
  public currentVertexName: string;
  public numberOfQuarterCircleDivisions: number;
  public monochrome: boolean;
  public currentMaterial: MgfMaterialDefinition | null;
  public entityNames: string[];
  public errorCodeMessages: string[];
  public nextFileContextId: number;
  public readerContext: ReaderContext | null;
  public currentMaterialName: string;
  public currentObjectName: string;
  public transformContext: TransformStackContext | null;
  public unNamedColorContext: ColorContext | null;
  public currentColor: ColorContext | null;
  public inSurface: boolean;
  public inComplex: boolean;
  public materials: MgfMaterialDefinition[] | null;

  public constructor() {
    super();
    this.parserConfig = new ParseOptionsContext();
    this.readerStackState = new ReaderDispatchContext();
    this.geometryBuildState = new GeometryAssemblyContext();
    this.materialState = new MaterialSelectionContext();
    this.colorRepository = new ColorRegistryContext();
    this.materialRepository = new MaterialRegistryContext();
    this.vertexRepository = new VertexRegistryContext();
    this.objectHierarchyState = new ObjectScopeContext();
    this.transformStack = new TransformScopeContext();
    this.singleSided = this.parserConfig.singleSided;
    this.currentVertexName = this.geometryBuildState.currentVertexName;
    this.numberOfQuarterCircleDivisions = this.parserConfig.numberOfQuarterCircleDivisions;
    this.monochrome = this.parserConfig.monochrome;
    this.currentMaterial = this.materialState.currentMaterial;
    this.entityNames = this.readerStackState.entityNames;
    this.errorCodeMessages = this.readerStackState.errorCodeMessages;
    this.nextFileContextId = this.readerStackState.nextFileContextId;
    this.readerContext = this.readerStackState.readerContext;
    this.currentMaterialName = this.materialState.currentMaterialName;
    this.currentObjectName = this.geometryBuildState.currentObjectName;
    this.transformContext = this.transformStack.transformContext;
    this.unNamedColorContext = this.colorRepository.unNamedColorContext;
    this.currentColor = this.colorRepository.currentColor;
    this.inSurface = this.geometryBuildState.inSurface;
    this.inComplex = this.geometryBuildState.inComplex;
    this.materials = this.materialState.materials;
  }
}
