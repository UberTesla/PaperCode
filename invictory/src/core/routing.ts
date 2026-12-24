import {
  attachTemporaryNode,
  buildRoutingGraph,
  EPS,
  manhattan,
  resolveEndpoint,
} from './routing-graph';
import type { GraphEdge } from './routing-graph';
import type { Point, ProximityRank, RouteResult, WarehouseLayout } from './types';

export function calculateRoute(
  layout: WarehouseLayout,
  from: string | Point,
  to: string | Point,
): RouteResult {
  const start = resolveEndpoint(layout, from);
  const end = resolveEndpoint(layout, to);
  const baseGraph = buildRoutingGraph(layout);

  const startId = '__START__';
  const endId = '__END__';
  const extraAdj = new Map<string, GraphEdge[]>();
  const extraPoints = new Map<string, Point>();

  attachTemporaryNode(startId, start.point, start.corridorId, layout, baseGraph, extraAdj, extraPoints);
  attachTemporaryNode(endId, end.point, end.corridorId, layout, baseGraph, extraAdj, extraPoints);

  if (start.corridorId === end.corridorId) {
    const weight = manhattan(start.point, end.point);
    extraAdj.get(startId)?.push({ to: endId, weight, corridorId: start.corridorId });
    extraAdj.get(endId)?.push({ to: startId, weight, corridorId: start.corridorId });
  }

  const dist = new Map<string, number>();
  const prev = new Map<string, { nodeId: string; corridorId: string }>();
  const visited = new Set<string>();
  const allIds = [...baseGraph.nodes.keys(), startId, endId];
  for (const id of allIds) dist.set(id, Number.POSITIVE_INFINITY);
  dist.set(startId, 0);

  while (true) {
    let current: string | undefined;
    let best = Number.POSITIVE_INFINITY;
    for (const id of allIds) {
      if (visited.has(id)) continue;
      const d = dist.get(id) ?? Number.POSITIVE_INFINITY;
      if (d < best) {
        best = d;
        current = id;
      }
    }
    if (!current || current === endId || best === Number.POSITIVE_INFINITY) break;
    visited.add(current);

    const edges = [...(baseGraph.adjacency.get(current) ?? []), ...(extraAdj.get(current) ?? [])];
    for (const edge of edges) {
      if (visited.has(edge.to)) continue;
      const alt = best + edge.weight;
      if (alt < (dist.get(edge.to) ?? Number.POSITIVE_INFINITY)) {
        dist.set(edge.to, alt);
        prev.set(edge.to, { nodeId: current, corridorId: edge.corridorId });
      }
    }
  }

  const totalDist = dist.get(endId) ?? Number.POSITIVE_INFINITY;
  if (!Number.isFinite(totalDist)) {
    throw new Error('No legal corridor route found between the specified points.');
  }

  const waypoints: Point[] = [];
  const usedCorridors: string[] = [];
  let cursor: string | undefined = endId;
  while (cursor) {
    const pt = extraPoints.get(cursor) ?? baseGraph.nodes.get(cursor)?.point;
    if (pt) {
      const last = waypoints[waypoints.length - 1];
      if (!last || manhattan(last, pt) > EPS) waypoints.push(pt);
    }
    const step = prev.get(cursor);
    if (step) usedCorridors.push(step.corridorId);
    cursor = step?.nodeId;
  }
  waypoints.reverse();

  const crossAisle = usedCorridors.find((c) => c === 'main-aisle' || c === 'back-aisle');
  const viaCorridor = crossAisle ?? start.corridorId;

  return {
    distanceSpans: Number(totalDist.toFixed(4)),
    waypoints,
    viaCorridor,
    originPoint: start.point,
    destinationPoint: end.point,
  };
}

export function rankBaysByProximity(
  layout: WarehouseLayout,
  origin: string | Point,
  options?: {
    includeNonStorable?: boolean;
    includeHeldOverflow?: boolean;
    limit?: number;
  },
): ProximityRank[] {
  const includeNonStorable = options?.includeNonStorable ?? false;
  const includeHeldOverflow = options?.includeHeldOverflow ?? false;

  const ranked: ProximityRank[] = [];
  for (const bay of layout.bays) {
    if (!includeNonStorable && !bay.isStorable) continue;
    if (!includeHeldOverflow && bay.role === 'held-overflow') continue;
    const route = calculateRoute(layout, origin, bay.id);
    ranked.push({
      bay,
      distanceSpans: route.distanceSpans,
      viaCorridor: route.viaCorridor,
    });
  }

  ranked.sort((a, b) => a.distanceSpans - b.distanceSpans || a.bay.id.localeCompare(b.bay.id));
  return options?.limit !== undefined ? ranked.slice(0, Math.max(0, options.limit)) : ranked;
}
