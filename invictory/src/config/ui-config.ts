import type { BayRole, OriginPreset, StackingPatternId } from '../core/types';

export const ORIGIN_PRESETS: readonly OriginPreset[] = [
  { id: 'main-west', label: 'Main Aisle — West Entry', point: { x: 0.45, y: 1.75 } },
  { id: 'w8-dock', label: '8 Dock (West Lane)', point: { x: 0.45, y: 5.375 } },
  { id: 'main-center', label: 'Main Aisle — Center', point: { x: 7.0, y: 1.75 } },
  { id: 'w11-portal', label: 'Warehouse 11 Portal (East)', point: { x: 14.0, y: 1.75 } },
  { id: 'back-center', label: 'Back Aisle — Center', point: { x: 5.45, y: 9.0 } },
];

export const DEFAULT_ORIGIN_PRESET_ID = 'main-west';
export const DEFAULT_STACKING_PATTERN: StackingPatternId = 'standard';
export const DEFAULT_MIN_CAPACITY = 0;
export const RECOMMENDATION_LIMIT = 12;

export const STACKING_PATTERN_ORDER: readonly StackingPatternId[] = [
  'standard',
  'flat',
  'straight-3',
  'straight-4',
];

export const BAY_ROLE_LABELS: Readonly<Record<BayRole, string>> = {
  standard: 'Standard Storage',
  'endcap-mixed': 'Endcap (2-Deep Mixed)',
  'legacy-edge': 'Legacy South Edge',
  'held-overflow': 'Held Overflow (Sort)',
  'forklift-parking': 'Forklift Parking',
};
