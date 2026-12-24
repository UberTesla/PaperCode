import { useState } from 'react';
import type { FormEvent } from 'react';
import { ORIGIN_PRESETS, STACKING_PATTERN_ORDER } from '../config/ui-config';
import { findBay } from '../core/layout';
import type {
  BayRecommendation,
  StackingPatternId,
  WarehouseLayout,
} from '../core/types';

export interface RecommenderPanelProps {
  readonly layout: WarehouseLayout;
  readonly originPresetId: string;
  readonly originBayId: string | null;
  readonly patternId: StackingPatternId;
  readonly minRequiredUnits: number;
  readonly includeOverflowEndCap: boolean;
  readonly includeHeldOverflow: boolean;
  readonly recommendations: readonly BayRecommendation[];
  readonly selectedBayId: string | null;
  readonly onChangeOriginPreset: (presetId: string) => void;
  readonly onClearOriginBay: () => void;
  readonly onChangePattern: (patternId: StackingPatternId) => void;
  readonly onChangeMinRequired: (value: number) => void;
  readonly onToggleOverflowEndCap: (checked: boolean) => void;
  readonly onToggleHeldOverflow: (checked: boolean) => void;
  readonly onSelectBayId: (bayId: string) => void;
}

const CUSTOM_ORIGIN_VALUE = '__CUSTOM_BAY__';

export function RecommenderPanel({
  layout,
  originPresetId,
  originBayId,
  patternId,
  minRequiredUnits,
  includeOverflowEndCap,
  includeHeldOverflow,
  recommendations,
  selectedBayId,
  onChangeOriginPreset,
  onClearOriginBay,
  onChangePattern,
  onChangeMinRequired,
  onToggleOverflowEndCap,
  onToggleHeldOverflow,
  onSelectBayId,
}: RecommenderPanelProps) {
  const [jumpQuery, setJumpQuery] = useState('');
  const [jumpError, setJumpError] = useState<string | null>(null);

  const handleJumpSubmit = (event: FormEvent<HTMLFormElement>) => {
    event.preventDefault();
    const raw = jumpQuery.trim();
    if (!raw) {
      setJumpError('Enter a bay ID or alias (e.g. D37, 818, E26).');
      return;
    }
    const found = findBay(layout, raw) ?? findBay(layout, raw.toUpperCase());
    if (!found) {
      setJumpError(`No bay found matching "${raw}".`);
      return;
    }
    setJumpError(null);
    onSelectBayId(found.id);
  };

  const handleOriginChange = (value: string) => {
    if (value === CUSTOM_ORIGIN_VALUE) return;
    onChangeOriginPreset(value);
  };

  const handleMinChange = (raw: string) => {
    const parsed = Number.parseInt(raw, 10);
    onChangeMinRequired(Number.isFinite(parsed) && parsed >= 0 ? parsed : 0);
  };

  return (
    <section className="panel" aria-label="Putaway controls and recommendations">
      <div className="panel-header">
        <h2>Putaway &amp; Routing</h2>
        {originBayId && (
          <button type="button" className="btn-link" onClick={onClearOriginBay}>
            Reset origin
          </button>
        )}
      </div>

      <form className="jump-form" onSubmit={handleJumpSubmit}>
        <label className="field-label" htmlFor="bay-jump">
          Jump to bay or alias
        </label>
        <div className="jump-row">
          <input
            id="bay-jump"
            type="text"
            value={jumpQuery}
            placeholder="e.g. B1, 818, E26"
            onChange={(e) => {
              setJumpQuery(e.target.value);
              if (jumpError) setJumpError(null);
            }}
          />
          <button type="submit" className="btn-primary">
            Go
          </button>
        </div>
        {jumpError && <p className="field-error">{jumpError}</p>}
      </form>

      <div className="field-group">
        <label className="field-label" htmlFor="origin-select">
          Origin point
        </label>
        <select
          id="origin-select"
          value={originBayId ? CUSTOM_ORIGIN_VALUE : originPresetId}
          onChange={(e) => handleOriginChange(e.target.value)}
        >
          {originBayId && (
            <option value={CUSTOM_ORIGIN_VALUE}>Bay {originBayId} (Custom)</option>
          )}
          {ORIGIN_PRESETS.map((preset) => (
            <option key={preset.id} value={preset.id}>
              {preset.label}
            </option>
          ))}
        </select>
      </div>

      <div className="field-group">
        <label className="field-label" htmlFor="pattern-select">
          Stacking pattern
        </label>
        <select
          id="pattern-select"
          value={patternId}
          onChange={(e) => onChangePattern(e.target.value as StackingPatternId)}
        >
          {STACKING_PATTERN_ORDER.map((id) => (
            <option key={id} value={id}>
              {layout.config.stackingPatterns[id].label}
            </option>
          ))}
        </select>
      </div>

      <div className="field-group">
        <label className="field-label" htmlFor="min-capacity">
          Minimum load size (units)
        </label>
        <input
          id="min-capacity"
          type="number"
          min={0}
          step={1}
          value={minRequiredUnits}
          onChange={(e) => handleMinChange(e.target.value)}
        />
      </div>

      <div className="toggle-list">
        <label className="toggle-row">
          <input
            type="checkbox"
            checked={includeOverflowEndCap}
            onChange={(e) => onToggleOverflowEndCap(e.target.checked)}
          />
          <span>Allow 1-deep end-bay overflow (discouraged)</span>
        </label>
        <label className="toggle-row">
          <input
            type="checkbox"
            checked={includeHeldOverflow}
            onChange={(e) => onToggleHeldOverflow(e.target.checked)}
          />
          <span>Include held overflow (811)</span>
        </label>
      </div>

      <div className="rec-section">
        <div className="panel-header">
          <h3>Closest Eligible Bays ({recommendations.length})</h3>
        </div>
        {recommendations.length === 0 ? (
          <p className="empty-hint">
            No storable bays meet the requested minimum capacity with current filters.
          </p>
        ) : (
          <ul className="rec-list">
            {recommendations.map((rec, index) => {
              const isSelected = selectedBayId === rec.bay.id;
              const label =
                rec.bay.aliases.length > 0
                  ? `${rec.bay.id} (${rec.bay.aliases.join(', ')})`
                  : rec.bay.id;
              const viaLabel =
                layout.corridorsById.get(rec.viaCorridor)?.label ?? rec.viaCorridor;
              return (
                <li key={rec.bay.id}>
                  <button
                    type="button"
                    className={`rec-row${isSelected ? ' is-selected' : ''}`}
                    onClick={() => onSelectBayId(rec.bay.id)}
                  >
                    <span className="rec-rank">#{index + 1}</span>
                    <span className="rec-main">
                      <span className="rec-title">{label}</span>
                      <span className="rec-meta">
                        {rec.distanceSpans.toFixed(2)} spans · via {viaLabel}
                      </span>
                    </span>
                    <span className="rec-cap">
                      <span>{rec.capacity.totalCapacity}</span>
                      {rec.needsOverflow && <span className="pill-warn">Overflow</span>}
                    </span>
                  </button>
                </li>
              );
            })}
          </ul>
        )}
      </div>
    </section>
  );
}
