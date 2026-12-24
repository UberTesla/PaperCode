export interface Point {
  readonly x: number;
  readonly y: number;
}

export interface RectBounds {
  readonly xMin: number;
  readonly xMax: number;
  readonly yMin: number;
  readonly yMax: number;
}

export type CorridorOrientation = 'horizontal' | 'vertical';

export type CardinalDirection = 'north' | 'south' | 'east' | 'west';

export type BayRole =
  | 'standard'
  | 'endcap-mixed'
  | 'legacy-edge'
  | 'held-overflow'
  | 'forklift-parking';

export type NonStorageZoneRole = 'office' | 'forklift-parking' | 'support';

export type StackingPatternId = 'standard' | 'flat' | 'straight-3' | 'straight-4';

export interface StackingPatternConfig {
  readonly label: string;
  readonly baseTiers: number;
  readonly hasPyramidCap: boolean;
  readonly capWidthDelta: number;
  readonly referenceWidth: number;
  readonly referencePerSlice: number;
}

export interface WarehouseMainConfig {
  readonly id: string;
  readonly label: string;
  readonly spansEW: number;
  readonly spansNS: number;
  readonly southShortSpan: {
    readonly yStart: number;
    readonly yEnd: number;
  };
  readonly footprintPolygon: ReadonlyArray<readonly [number, number]>;
}

export interface WarehouseStubConfig {
  readonly id: string;
  readonly label: string;
  readonly status: 'placeholder';
  readonly detailedMappingDeferred: boolean;
  readonly spansEW: number;
  readonly spansNS: number;
  readonly bounds: RectBounds;
  readonly portalPoint: Point;
}

export interface CorridorConfig {
  readonly id: string;
  readonly label: string;
  readonly orientation: CorridorOrientation;
  readonly bounds: RectBounds;
  readonly centerX?: number;
  readonly centerY?: number;
}

export interface NonStorageZoneConfig {
  readonly id: string;
  readonly role: NonStorageZoneRole;
  readonly label: string;
  readonly polygon: ReadonlyArray<readonly [number, number]>;
}

export interface EndBayRuleConfig {
  readonly widthUnits: number;
  readonly extensionPastBeamUnits: number;
  readonly overflowEndCapDepth: number;
  readonly overflowDiscouraged: boolean;
  readonly overflowWarning: string;
}

export interface AisleGeneratorConfig {
  readonly key: string;
  readonly prefix: string;
  readonly side: string;
  readonly start: number;
  readonly end: number;
  readonly step: number;
  readonly slotCount?: number;
  readonly yStart: number;
  readonly yEnd: number;
  readonly xMin: number;
  readonly xMax: number;
  readonly accessCorridorId: string;
  readonly facing: CardinalDirection;
  readonly bayWidthUnits: number;
  readonly bayDepthUnits: number;
  readonly role?: BayRole;
  readonly applyEndBayRule: boolean;
  readonly notes?: string;
}

export interface EdgeBayExplicitItem {
  readonly id: string;
  readonly aliases?: readonly string[];
  readonly aisle?: string;
}

export interface EdgeBayGeneratorConfig {
  readonly key: string;
  readonly edge: 'north' | 'south';
  readonly start?: number;
  readonly end?: number;
  readonly step?: number;
  readonly items?: readonly EdgeBayExplicitItem[];
  readonly xStart: number;
  readonly spanPerBay: number;
  readonly yMin: number;
  readonly yMax: number;
  readonly accessCorridorId: string;
  readonly facing: CardinalDirection;
  readonly bayWidthUnits: number;
  readonly bayDepthUnits: number;
  readonly role?: BayRole;
  readonly notes?: string;
}

export interface BayOverrideConfig {
  readonly role?: BayRole;
  readonly isStorable?: boolean;
  readonly isGeneralPutaway?: boolean;
  readonly notes?: string;
}

export interface WarehouseConfig {
  readonly version: string;
  readonly unit: string;
  readonly origin: string;
  readonly warehouses: {
    readonly w8_10: WarehouseMainConfig;
    readonly w11Stub: WarehouseStubConfig;
  };
  readonly corridors: readonly CorridorConfig[];
  readonly nonStorageZones: readonly NonStorageZoneConfig[];
  readonly endBayRule: EndBayRuleConfig;
  readonly backToBackPairs: ReadonlyArray<readonly [string, string]>;
  readonly aisleGenerators: readonly AisleGeneratorConfig[];
  readonly edgeBayGenerators: readonly EdgeBayGeneratorConfig[];
  readonly bayOverrides: Readonly<Record<string, BayOverrideConfig>>;
  readonly stackingPatterns: Readonly<Record<StackingPatternId, StackingPatternConfig>>;
}

export interface Bay {
  readonly id: string;
  readonly aliases: readonly string[];
  readonly aisle: string;
  readonly side: string;
  readonly sourceKey: string;
  readonly role: BayRole;
  readonly bounds: RectBounds;
  readonly center: Point;
  readonly accessCorridorId: string;
  readonly accessPoint: Point;
  readonly facing: CardinalDirection;
  readonly widthUnits: number;
  readonly depthUnits: number;
  readonly isEndBay: boolean;
  readonly extensionPastBeamUnits: number;
  readonly overflowEndCapAllowed: boolean;
  readonly overflowEndCapDepth: number;
  readonly overflowDiscouraged: boolean;
  readonly overflowWarning?: string;
  readonly isStorable: boolean;
  readonly isGeneralPutaway: boolean;
  readonly notes?: string;
}

export interface WarehouseLayout {
  readonly config: WarehouseConfig;
  readonly bays: readonly Bay[];
  readonly baysById: ReadonlyMap<string, Bay>;
  readonly aliasMap: ReadonlyMap<string, string>;
  readonly corridorsById: ReadonlyMap<string, CorridorConfig>;
  readonly worldBounds: RectBounds;
}

export interface RouteResult {
  readonly distanceSpans: number;
  readonly waypoints: readonly Point[];
  readonly viaCorridor: string;
  readonly originPoint: Point;
  readonly destinationPoint: Point;
}

export interface ProximityRank {
  readonly bay: Bay;
  readonly distanceSpans: number;
  readonly viaCorridor: string;
}

export interface BayCapacityResult {
  readonly bayId: string;
  readonly patternId: StackingPatternId;
  readonly perRowCapacity: number;
  readonly baseCapacity: number;
  readonly overflowCapacity: number;
  readonly totalCapacity: number;
  readonly overflowApplied: boolean;
  readonly overflowDiscouraged: boolean;
  readonly warning?: string;
}

export interface OriginPreset {
  readonly id: string;
  readonly label: string;
  readonly point: Point;
}

export interface RecommendationQuery {
  readonly origin: string | Point;
  readonly patternId: StackingPatternId;
  readonly minRequiredUnits: number;
  readonly includeOverflowEndCap: boolean;
  readonly includeHeldOverflow: boolean;
  readonly limit: number;
}

export interface BayRecommendation {
  readonly bay: Bay;
  readonly distanceSpans: number;
  readonly viaCorridor: string;
  readonly capacity: BayCapacityResult;
  readonly needsOverflow: boolean;
}
