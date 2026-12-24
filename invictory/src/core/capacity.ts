import type {
  Bay,
  BayCapacityResult,
  StackingPatternConfig,
  StackingPatternId,
} from './types';

export function calculateSliceCapacity(pattern: StackingPatternConfig, widthUnits: number): number {
  const safeWidth = Math.max(0, Math.floor(widthUnits));
  const base = safeWidth * pattern.baseTiers;
  const cap = pattern.hasPyramidCap ? Math.max(0, safeWidth + pattern.capWidthDelta) : 0;
  return base + cap;
}

export function calculateBayCapacity(
  bay: Bay,
  patternId: StackingPatternId,
  patterns: Readonly<Record<StackingPatternId, StackingPatternConfig>>,
  options?: { includeOverflowEndCap?: boolean },
): BayCapacityResult {
  const pattern = patterns[patternId];
  const perRowCapacity = calculateSliceCapacity(pattern, bay.widthUnits);

  if (!bay.isStorable) {
    return {
      bayId: bay.id,
      patternId,
      perRowCapacity,
      baseCapacity: 0,
      overflowCapacity: 0,
      totalCapacity: 0,
      overflowApplied: false,
      overflowDiscouraged: false,
      warning: bay.notes,
    };
  }

  const baseCapacity = perRowCapacity * bay.depthUnits;
  const includeOverflow = Boolean(options?.includeOverflowEndCap) && bay.overflowEndCapAllowed;
  const overflowCapacity = includeOverflow ? perRowCapacity * bay.overflowEndCapDepth : 0;

  return {
    bayId: bay.id,
    patternId,
    perRowCapacity,
    baseCapacity,
    overflowCapacity,
    totalCapacity: baseCapacity + overflowCapacity,
    overflowApplied: includeOverflow,
    overflowDiscouraged: includeOverflow && bay.overflowDiscouraged,
    warning: includeOverflow ? bay.overflowWarning : undefined,
  };
}

export function calculateRemainingCapacity(
  bay: Bay,
  patternId: StackingPatternId,
  patterns: Readonly<Record<StackingPatternId, StackingPatternConfig>>,
  occupiedCount: number,
  options?: { includeOverflowEndCap?: boolean },
): number {
  const result = calculateBayCapacity(bay, patternId, patterns, options);
  return Math.max(0, result.totalCapacity - Math.max(0, occupiedCount));
}
