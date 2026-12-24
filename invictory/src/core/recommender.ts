import { calculateBayCapacity } from './capacity';
import { rankBaysByProximity } from './routing';
import type { BayRecommendation, RecommendationQuery, WarehouseLayout } from './types';

export function recommendBays(
  layout: WarehouseLayout,
  query: RecommendationQuery,
): BayRecommendation[] {
  const minRequired = Math.max(0, query.minRequiredUnits);
  const candidates = rankBaysByProximity(layout, query.origin, {
    includeNonStorable: false,
    includeHeldOverflow: query.includeHeldOverflow,
  });

  const results: BayRecommendation[] = [];
  for (const item of candidates) {
    const capacity = calculateBayCapacity(
      item.bay,
      query.patternId,
      layout.config.stackingPatterns,
      { includeOverflowEndCap: query.includeOverflowEndCap },
    );

    if (capacity.totalCapacity < minRequired) continue;

    results.push({
      bay: item.bay,
      distanceSpans: item.distanceSpans,
      viaCorridor: item.viaCorridor,
      capacity,
      needsOverflow: minRequired > capacity.baseCapacity && capacity.overflowApplied,
    });

    if (results.length >= Math.max(0, query.limit)) break;
  }

  return results;
}
