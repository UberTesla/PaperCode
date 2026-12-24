import type {
  AisleGeneratorConfig,
  Bay,
  BayOverrideConfig,
  CorridorConfig,
  EdgeBayGeneratorConfig,
  Point,
  RectBounds,
  WarehouseConfig,
  WarehouseLayout,
} from './types';

function computeCenter(bounds: RectBounds): Point {
  return {
    x: (bounds.xMin + bounds.xMax) / 2,
    y: (bounds.yMin + bounds.yMax) / 2,
  };
}

function computeAccessPoint(bounds: RectBounds, corridor: CorridorConfig): Point {
  const center = computeCenter(bounds);
  if (corridor.orientation === 'vertical') {
    return {
      x: corridor.centerX ?? (corridor.bounds.xMin + corridor.bounds.xMax) / 2,
      y: center.y,
    };
  }
  return {
    x: center.x,
    y: corridor.centerY ?? (corridor.bounds.yMin + corridor.bounds.yMax) / 2,
  };
}

function applyOverride(base: Bay, override: BayOverrideConfig | undefined): Bay {
  if (!override) return base;
  return {
    ...base,
    role: override.role ?? base.role,
    isStorable: override.isStorable ?? base.isStorable,
    isGeneralPutaway: override.isGeneralPutaway ?? base.isGeneralPutaway,
    notes: override.notes ?? base.notes,
  };
}

function expandAisleGenerator(
  gen: AisleGeneratorConfig,
  config: WarehouseConfig,
  corridorsById: ReadonlyMap<string, CorridorConfig>,
): Bay[] {
  const corridor = corridorsById.get(gen.accessCorridorId);
  if (!corridor) {
    throw new Error(`Unknown accessCorridorId "${gen.accessCorridorId}" for aisle "${gen.key}"`);
  }

  const numbers: number[] = [];
  for (let n = gen.start; n <= gen.end; n += gen.step) {
    numbers.push(n);
  }

  const totalSlots = gen.slotCount ?? numbers.length;
  const pitch = (gen.yEnd - gen.yStart) / totalSlots;
  const rule = config.endBayRule;

  return numbers.map((num, idx) => {
    const id = `${gen.prefix}${num}`;
    const yMin = gen.yStart + idx * pitch;
    const yMax = yMin + pitch;
    const bounds: RectBounds = { xMin: gen.xMin, xMax: gen.xMax, yMin, yMax };
    const isEndBay = gen.applyEndBayRule && (idx === 0 || idx === numbers.length - 1);

    const bay: Bay = {
      id,
      aliases: [],
      aisle: gen.prefix,
      side: gen.side,
      sourceKey: gen.key,
      role: gen.role ?? 'standard',
      bounds,
      center: computeCenter(bounds),
      accessCorridorId: gen.accessCorridorId,
      accessPoint: computeAccessPoint(bounds, corridor),
      facing: gen.facing,
      widthUnits: isEndBay ? rule.widthUnits : gen.bayWidthUnits,
      depthUnits: gen.bayDepthUnits,
      isEndBay,
      extensionPastBeamUnits: isEndBay ? rule.extensionPastBeamUnits : 0,
      overflowEndCapAllowed: isEndBay,
      overflowEndCapDepth: isEndBay ? rule.overflowEndCapDepth : 0,
      overflowDiscouraged: isEndBay ? rule.overflowDiscouraged : false,
      overflowWarning: isEndBay ? rule.overflowWarning : undefined,
      isStorable: true,
      isGeneralPutaway: true,
      notes: gen.notes,
    };

    return applyOverride(bay, config.bayOverrides[id]);
  });
}

function expandEdgeGenerator(
  gen: EdgeBayGeneratorConfig,
  config: WarehouseConfig,
  corridorsById: ReadonlyMap<string, CorridorConfig>,
): Bay[] {
  const corridor = corridorsById.get(gen.accessCorridorId);
  if (!corridor) {
    throw new Error(`Unknown accessCorridorId "${gen.accessCorridorId}" for edge "${gen.key}"`);
  }

  const entries: Array<{ id: string; aliases: readonly string[]; aisle: string }> = [];
  if (gen.items && gen.items.length > 0) {
    for (const item of gen.items) {
      entries.push({
        id: item.id,
        aliases: item.aliases ?? [],
        aisle: item.aisle ?? gen.edge,
      });
    }
  } else if (gen.start !== undefined && gen.end !== undefined) {
    const step = gen.step ?? 1;
    for (let n = gen.start; n <= gen.end; n += step) {
      entries.push({ id: String(n), aliases: [], aisle: gen.edge });
    }
  }

  return entries.map((entry, idx) => {
    const xMin = gen.xStart + idx * gen.spanPerBay;
    const xMax = xMin + gen.spanPerBay;
    const bounds: RectBounds = { xMin, xMax, yMin: gen.yMin, yMax: gen.yMax };

    const bay: Bay = {
      id: entry.id,
      aliases: entry.aliases,
      aisle: entry.aisle,
      side: gen.edge,
      sourceKey: gen.key,
      role: gen.role ?? 'standard',
      bounds,
      center: computeCenter(bounds),
      accessCorridorId: gen.accessCorridorId,
      accessPoint: computeAccessPoint(bounds, corridor),
      facing: gen.facing,
      widthUnits: gen.bayWidthUnits,
      depthUnits: gen.bayDepthUnits,
      isEndBay: false,
      extensionPastBeamUnits: 0,
      overflowEndCapAllowed: false,
      overflowEndCapDepth: 0,
      overflowDiscouraged: false,
      isStorable: true,
      isGeneralPutaway: true,
      notes: gen.notes,
    };

    return applyOverride(bay, config.bayOverrides[entry.id]);
  });
}

export function generateWarehouseLayout(config: WarehouseConfig): WarehouseLayout {
  const corridorsById = new Map<string, CorridorConfig>();
  for (const corridor of config.corridors) {
    corridorsById.set(corridor.id, corridor);
  }

  const bays: Bay[] = [];
  for (const gen of config.aisleGenerators) {
    bays.push(...expandAisleGenerator(gen, config, corridorsById));
  }
  for (const gen of config.edgeBayGenerators) {
    bays.push(...expandEdgeGenerator(gen, config, corridorsById));
  }

  const baysById = new Map<string, Bay>();
  const aliasMap = new Map<string, string>();
  for (const bay of bays) {
    baysById.set(bay.id, bay);
    for (const alias of bay.aliases) {
      aliasMap.set(alias, bay.id);
    }
  }

  const main = config.warehouses.w8_10;
  const stub = config.warehouses.w11Stub;
  const worldBounds: RectBounds = {
    xMin: Math.min(0, stub.bounds.xMin),
    xMax: Math.max(main.spansEW, stub.bounds.xMax),
    yMin: Math.min(0, stub.bounds.yMin),
    yMax: Math.max(main.spansNS, stub.bounds.yMax),
  };

  return {
    config,
    bays,
    baysById,
    aliasMap,
    corridorsById,
    worldBounds,
  };
}

export function findBay(layout: WarehouseLayout, idOrAlias: string): Bay | undefined {
  const normalized = idOrAlias.trim();
  const direct = layout.baysById.get(normalized);
  if (direct) return direct;
  const canonicalId = layout.aliasMap.get(normalized);
  return canonicalId ? layout.baysById.get(canonicalId) : undefined;
}
