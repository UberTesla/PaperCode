import { BAY_ROLE_LABELS, STACKING_PATTERN_ORDER } from '../config/ui-config';
import { calculateBayCapacity } from '../core/capacity';
import type {
  Bay,
  RouteResult,
  StackingPatternId,
  WarehouseLayout,
} from '../core/types';

export interface BayInspectorProps {
  readonly layout: WarehouseLayout;
  readonly bay: Bay | undefined;
  readonly patternId: StackingPatternId;
  readonly includeOverflowEndCap: boolean;
  readonly originBayId: string | null;
  readonly route: RouteResult | null;
  readonly onUseAsOrigin: (bayId: string) => void;
  readonly onClearSelection: () => void;
}

export function BayInspector({
  layout,
  bay,
  patternId,
  includeOverflowEndCap,
  originBayId,
  route,
  onUseAsOrigin,
  onClearSelection,
}: BayInspectorProps) {
  if (!bay) {
    return (
      <section className="panel" aria-label="Bay inspector">
        <h2>Bay Inspector</h2>
        <p className="empty-hint">
          Click any bay on the map or pick a recommendation to inspect capacity and route.
        </p>
      </section>
    );
  }

  const isOriginBay = originBayId === bay.id;
  const viaLabel = route
    ? (layout.corridorsById.get(route.viaCorridor)?.label ?? route.viaCorridor)
    : '';
  const atOrigin = isOriginBay || (route !== null && route.distanceSpans === 0);

  return (
    <section className="panel" aria-label={`Bay inspector for ${bay.id}`}>
      <div className="panel-header">
        <div>
          <h2>
            Bay {bay.id}
            {bay.aliases.length > 0 && (
              <span className="alias-text"> ({bay.aliases.join(', ')})</span>
            )}
          </h2>
          <span className={`role-badge role-${bay.role}`}>
            {BAY_ROLE_LABELS[bay.role]}
          </span>
        </div>
        <button type="button" className="btn-link" onClick={onClearSelection}>
          Clear
        </button>
      </div>

      <dl className="meta-grid">
        <div>
          <dt>Aisle / Side</dt>
          <dd>
            {bay.aisle} · {bay.side}
          </dd>
        </div>
        <div>
          <dt>Facing</dt>
          <dd>{bay.facing}</dd>
        </div>
        <div>
          <dt>Center (spans)</dt>
          <dd>
            ({bay.center.x.toFixed(2)}, {bay.center.y.toFixed(2)})
          </dd>
        </div>
        <div>
          <dt>Access Point</dt>
          <dd>
            ({bay.accessPoint.x.toFixed(2)}, {bay.accessPoint.y.toFixed(2)})
          </dd>
        </div>
        <div>
          <dt>Dimensions</dt>
          <dd>
            {bay.widthUnits} wide × {bay.depthUnits} deep
          </dd>
        </div>
        <div>
          <dt>End Bay</dt>
          <dd>{bay.isEndBay ? `Yes (+${bay.extensionPastBeamUnits} past beam)` : 'No'}</dd>
        </div>
      </dl>

      {bay.notes && <p className="inspector-note">{bay.notes}</p>}

      <div className="route-box">
        <div className="route-summary">
          <strong>Route:</strong>{' '}
          {atOrigin
            ? 'At origin (0.00 spans)'
            : route
              ? `${route.distanceSpans.toFixed(2)} spans via ${viaLabel}`
              : 'Unavailable'}
        </div>
        <button
          type="button"
          className="btn-secondary"
          disabled={isOriginBay}
          onClick={() => onUseAsOrigin(bay.id)}
        >
          {isOriginBay ? 'Active Origin' : 'Use as Origin'}
        </button>
      </div>

      <h3>Stacking Capacity</h3>
      <table className="cap-table">
        <thead>
          <tr>
            <th>Pattern</th>
            <th>Row</th>
            <th>Base</th>
            <th>Total</th>
          </tr>
        </thead>
        <tbody>
          {STACKING_PATTERN_ORDER.map((id) => {
            const cap = calculateBayCapacity(
              bay,
              id,
              layout.config.stackingPatterns,
              { includeOverflowEndCap },
            );
            const isActive = id === patternId;
            return (
              <tr key={id} className={isActive ? 'is-active' : undefined}>
                <td>{id}</td>
                <td>{cap.perRowCapacity}</td>
                <td>{cap.baseCapacity}</td>
                <td>
                  {cap.totalCapacity}
                  {cap.overflowCapacity > 0 && (
                    <span className="cap-plus"> (+{cap.overflowCapacity})</span>
                  )}
                </td>
              </tr>
            );
          })}
        </tbody>
      </table>

      {bay.overflowEndCapAllowed && includeOverflowEndCap && bay.overflowWarning && (
        <p className="warning-banner">{bay.overflowWarning}</p>
      )}
      {!bay.isStorable && (
        <p className="warning-banner">Non-storable bay — excluded from putaway rankings.</p>
      )}
    </section>
  );
}
