import type { BayRole, NonStorageZoneRole } from '../core/types';

export interface LegendEntry {
  readonly label: string;
  readonly fill: string;
  readonly stroke: string;
  readonly dashed?: boolean;
}

export const MAP_SCALE = 48;
export const MAP_PADDING_SPANS = 0.85;

export const MAP_STROKE = {
  wall: 2.5,
  stub: 2,
  grid: 0.75,
  gridShort: 1,
  bay: 1,
  bayRecommended: 1.6,
  baySelected: 2.5,
  zone: 1.25,
  route: 3.5,
  routeMarkerRadius: 5.5,
} as const;

export const MAP_FONT = {
  bayLabel: 9,
  bayLabelCompact: 7.5,
  aisleLabel: 10,
  zoneLabel: 9.5,
  axisLabel: 9.5,
  stubTitle: 12,
  stubSub: 9.5,
  compass: 10,
} as const;

export const MAP_COLORS = {
  background: '#0f172a',
  warehouseFill: '#1e293b',
  warehouseStroke: '#cbd5e1',
  gridLine: '#334155',
  shortSpanFill: 'rgba(251, 191, 36, 0.14)',
  shortSpanStroke: '#fbbf24',
  corridorFill: '#3b3324',
  corridorStroke: '#927947',
  driveAisleFill: '#163832',
  driveAisleStroke: '#34d399',
  stubFill: '#172033',
  stubStroke: '#64748b',
  routeStroke: '#38bdf8',
  routeNode: '#0ea5e9',
  originMarker: '#22c55e',
  originBayStroke: '#22c55e',
  recommendedStroke: '#38bdf8',
  baySelectedStroke: '#f8fafc',
  endBayAccent: '#f59e0b',
  textPrimary: '#f1f5f9',
  textMuted: '#94a3b8',
  textDark: '#0f172a',
} as const;

export const BAY_ROLE_STYLE: Record<BayRole, { fill: string; stroke: string; text: string }> = {
  standard: { fill: '#26354d', stroke: '#64748b', text: '#e2e8f0' },
  'endcap-mixed': { fill: '#3f2e4f', stroke: '#a855f7', text: '#f3e8ff' },
  'legacy-edge': { fill: '#2d3b4e', stroke: '#94a3b8', text: '#cbd5e1' },
  'held-overflow': { fill: '#5c3317', stroke: '#f97316', text: '#ffedd5' },
  'forklift-parking': { fill: '#334155', stroke: '#eab308', text: '#fef08a' },
};

export const ZONE_ROLE_STYLE: Record<NonStorageZoneRole, { fill: string; stroke: string; text: string }> = {
  office: { fill: '#1e3a5f', stroke: '#60a5fa', text: '#dbeafe' },
  'forklift-parking': { fill: '#3b3520', stroke: '#eab308', text: '#fef08a' },
  support: { fill: '#292f3b', stroke: '#94a3b8', text: '#cbd5e1' },
};

export const MAP_LEGEND: readonly LegendEntry[] = [
  { label: 'Main / Back Aisle & West Lane', fill: MAP_COLORS.corridorFill, stroke: MAP_COLORS.corridorStroke },
  { label: 'N–S Drive Aisles (B–E)', fill: MAP_COLORS.driveAisleFill, stroke: MAP_COLORS.driveAisleStroke },
  { label: 'Standard Bay', fill: BAY_ROLE_STYLE.standard.fill, stroke: BAY_ROLE_STYLE.standard.stroke },
  { label: 'Aisle A Endcap (2-deep mixed)', fill: BAY_ROLE_STYLE['endcap-mixed'].fill, stroke: BAY_ROLE_STYLE['endcap-mixed'].stroke },
  { label: 'Held Overflow (811)', fill: BAY_ROLE_STYLE['held-overflow'].fill, stroke: BAY_ROLE_STYLE['held-overflow'].stroke },
  { label: 'Forklift Parking (E / E26)', fill: BAY_ROLE_STYLE['forklift-parking'].fill, stroke: BAY_ROLE_STYLE['forklift-parking'].stroke },
  { label: 'Office (O)', fill: ZONE_ROLE_STYLE.office.fill, stroke: ZONE_ROLE_STYLE.office.stroke },
  { label: 'End Bay (4-wide, +4 ext.)', fill: BAY_ROLE_STYLE.standard.fill, stroke: MAP_COLORS.endBayAccent },
  { label: 'Origin Marker / Bay', fill: MAP_COLORS.originMarker, stroke: MAP_COLORS.originBayStroke },
  { label: 'Active Route / Recommended', fill: 'transparent', stroke: MAP_COLORS.recommendedStroke },
  { label: 'Warehouse 11 Stub (deferred)', fill: MAP_COLORS.stubFill, stroke: MAP_COLORS.stubStroke, dashed: true },
];
