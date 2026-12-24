import { findBay } from './layout';
import type {
  CorridorConfig,
  Point,
  ProximityRank,
  RouteResult,
  WarehouseLayout,
} from './types';

interface GraphNode {
  readonly id: string;
  readonly point: Point;
  readonly corridorIds: readonly string[];
}

interface GraphEdge {
  readonly to: string;
  readonly weight: number;
  readonly corridorId: string;
}

interface RoutingGraph {
  readonly nodes: Map<string, GraphNode>;
  readonly adjacency: Map<string, GraphEdge[]>;
  readonly corridorNodes: Map<string, string[]>;
}

const EPS = 1e-6;

function manhattan(a: Point, b: Point): number {
  return Math.abs(a.x - b.x) + Math.abs(a.y - b.y);
}

function nodeKey(p: Point): string {
  return `${p.x.toFixed(4)},${p.y.toFixed(4)}`;
}

function getCorridorCenter(c: CorridorConfig): number {
  if (c.orientation === 'horizontal') {
    return c.centerY ?? (c.bounds.yMin + c.bounds.yMax) / 2;
  }
  return c.centerX ?? (c.bounds.xMin + c.bounds.xMax) / 2;
}

function addEdge(adj: Map<string, GraphEdge[]>, from: string, to: string, weight: number, corridorId: string): void {
  const fromList = adj.get(from);
  const toList = adj.get(to);
  if (!fromList || !toList || from === to) return;
  fromList.push({ to, weight, corridorId });
  toList.push({ to: from, weight, corridorId });
}

function buildRoutingGraph(layout: WarehouseLayout): RoutingGraph {
  const nodes = new Map<string, GraphNode>();
  const adjacency = new Map<string, GraphEdge[]>();
  const corridorNodes = new Map<string, string[]>();

  const ensureNode = (point: Point, corridorId: string): string => {
    const id = nodeKey(point);
    const existing = nodes.get(id);
    if (existing) {
      if (!existing.corridorIds.includes(corridorId)) {
        nodes.set(id, { ...existing, corridorIds: [...existing.corridorIds, corridorId] });
      }
    } else {
      nodes.set(id, { id, point, corridorIds: [corridorId] });
      adjacency.set(id, []);
    }
    const list = corridorNodes.get(corridorId) ?? [];
    if (!list.includes(id)) {
      list.push(id);
      corridorNodes.set(corridorId, list);
    }
    return id;
  };

  const horizontals = layout.config.corridors.filter((c) => c.orientation === 'horizontal');
  const verticals = layout.config.corridors.filter((c) => c.orientation === 'vertical');

  for (const h of horizontals) {
    const hY = getCorridorCenter(h);
    for (const v of verticals) {
      const vX = getCorridorCenter(v);
      const xInRange = vX >= h.bounds.xMin - EPS && vX <= h.bounds.xMax + EPS;
      const yInRange = hY >= v.bounds.yMin - EPS && hY <= v.bounds.yMax + EPS;
      if (xInRange && yInRange) {
        ensureNode({ x: vX, y: hY }, h.id);
        ensureNode({ x: vX, y: hY }, v.id);
      }
    }
  }

  const portal = layout.config.warehouses.w11Stub.portalPoint;
  for (const h of horizontals) {
    const hY = getCorridorCenter(h);
    if (
      Math.abs(portal.y - hY) <= 0.5 + EPS &&
      portal.x >= h.bounds.xMin - EPS &&
      portal.x <= h.bounds.xMax + EPS
    ) {
      ensureNode({ x: portal.x, y: hY }, h.id);
    }
  }

  for (const corridor of layout.config.corridors) {
    const list = corridorNodes.get(corridor.id) ?? [];
    list.sort((idA, idB) => {
      const a = nodes.get(idA)!.point;
      const b = nodes.get(idB)!.point;
      return corridor.orientation === 'horizontal' ? a.x - b.x : a.y - b.y;
    });
    for (let i = 0; i < list.length - 1; i += 1) {
      const a = nodes.get(list[i])!;
      const b = nodes.get(list[i + 1])!;
      addEdge(adjacency, a.id, b.id, manhattan(a.point, b.point), corridor.id);
    }
  }

  return { nodes, adjacency, corridorNodes };
}

function resolveEndpoint(
  layout: WarehouseLayout,
  target: string | Point,
): { point: Point; corridorId: string } {
  if (typeof target === 'string') {
    const bay = findBay(layout, target);
    if (!bay) {
      throw new Error(`Unknown bay ID or alias: "${target}"`);
    }
    return { point: bay.accessPoint, corridorId: bay.accessCorridorId };
  }

  let bestCorridor: CorridorConfig | undefined;
  let bestPoint: Point = target;
  let bestDist = Number.POSITIVE_INFINITY;

  for (const corridor of layout.config.corridors) {
    const center = getCorridorCenter(corridor);
    const projected: Point =
      corridor.orientation === 'horizontal'
        ? {
            x: Math.min(Math.max(target.x, corridor.bounds.xMin), corridor.bounds.xMax),
            y: center,
          }
        : {
            x: center,
            y: Math.min(Math.max(target.y, corridor.bounds.yMin), corridor.bounds.yMax),
          };
    const d = manhattan(target, projected);
    if (d < bestDist) {
      bestDist = d;
      bestCorridor = corridor;
      bestPoint = projected;
    }
  }

  if (!bestCorridor) {
    throw new Error('Warehouse layout contains no corridors for routing.');
  }
  return { point: bestPoint, corridorId: bestCorridor.id };
}

function attachTemporaryNode(
  tempId: string,
  point: Point,
  corridorId: string,
  layout: WarehouseLayout,
  baseGraph: RoutingGraph,
  extraAdj: Map<string, GraphEdge[]>,
  extraPoints: Map<string, Point>,
): void {
  extraPoints.set(tempId, point);
  const corridor = layout.corridorsById.get(corridorId);
  const ids = baseGraph.corridorNodes.get(corridorId) ?? [];
  if (!corridor || ids.length === 0) return;

  const tempEdges: GraphEdge[] = [];
  extraAdj.set(tempId, tempEdges);

  for (const id of ids) {
    const node = baseGraph.nodes.get(id)!;
    const weight = manhattan(point, node.point);
    tempEdges.push({ to: id, weight, corridorId });
    const reverse = extraAdj.get(id) ?? [];
    reverse.push({ to: tempId, weight, corridorId });
    extraAdj.set(id, reverse);
  }
}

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
