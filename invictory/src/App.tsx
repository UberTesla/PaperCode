import { useMemo, useState } from 'react';
import { BayInspector } from './components/BayInspector';
import { FloorplanMap } from './components/FloorplanMap';
import { RecommenderPanel } from './components/RecommenderPanel';
import { MAP_LEGEND } from './config/map-theme';
import {
  DEFAULT_MIN_CAPACITY,
  DEFAULT_ORIGIN_PRESET_ID,
  DEFAULT_STACKING_PATTERN,
  ORIGIN_PRESETS,
  RECOMMENDATION_LIMIT,
} from './config/ui-config';
import { findBay, generateWarehouseLayout } from './core/layout';
import { recommendBays } from './core/recommender';
import { calculateRoute } from './core/routing';
import type { Bay, StackingPatternId, WarehouseConfig } from './core/types';
import rawWarehouseConfig from './data/warehouse-config.json';
import './App.css';

const warehouseConfig = rawWarehouseConfig as unknown as WarehouseConfig;

export function App() {
  const layout = useMemo(() => generateWarehouseLayout(warehouseConfig), []);

  const [originPresetId, setOriginPresetId] = useState(DEFAULT_ORIGIN_PRESET_ID);
  const [originBayId, setOriginBayId] = useState<string | null>(null);
  const [selectedBayId, setSelectedBayId] = useState<string | null>(null);
  const [patternId, setPatternId] = useState<StackingPatternId>(DEFAULT_STACKING_PATTERN);
  const [minRequiredUnits, setMinRequiredUnits] = useState(DEFAULT_MIN_CAPACITY);
  const [includeOverflowEndCap, setIncludeOverflowEndCap] = useState(false);
  const [includeHeldOverflow, setIncludeHeldOverflow] = useState(false);

  const activePreset = useMemo(
    () => ORIGIN_PRESETS.find((p) => p.id === originPresetId) ?? ORIGIN_PRESETS[0],
    [originPresetId],
  );

  const originBay = useMemo(
    () => (originBayId ? findBay(layout, originBayId) : undefined),
    [layout, originBayId],
  );

  const originTarget = originBay ? originBay.id : activePreset.point;
  const originPoint = originBay ? originBay.accessPoint : activePreset.point;

  const selectedBay = useMemo(
    () => (selectedBayId ? findBay(layout, selectedBayId) : undefined),
    [layout, selectedBayId],
  );

  const recommendations = useMemo(
    () =>
      recommendBays(layout, {
        origin: originTarget,
        patternId,
        minRequiredUnits,
        includeOverflowEndCap,
        includeHeldOverflow,
        limit: RECOMMENDATION_LIMIT,
      }),
    [layout, originTarget, patternId, minRequiredUnits, includeOverflowEndCap, includeHeldOverflow],
  );

  const recommendedBayIds = useMemo(
    () => new Set(recommendations.map((rec) => rec.bay.id)),
    [recommendations],
  );

  const activeRoute = useMemo(() => {
    if (!selectedBay) return null;
    return calculateRoute(layout, originTarget, selectedBay.id);
  }, [layout, originTarget, selectedBay]);

  const handleSelectBay = (bay: Bay) => {
    setSelectedBayId(bay.id);
  };

  const handleChangeOriginPreset = (presetId: string) => {
    setOriginPresetId(presetId);
    setOriginBayId(null);
  };

  return (
    <main className="app-shell">
      <header className="app-header">
        <h1>InVictory v{warehouseConfig.version}</h1>
        <p className="app-subtitle">
          Warehouses 8 &amp; 10 ({warehouseConfig.warehouses.w8_10.spansEW} ×{' '}
          {warehouseConfig.warehouses.w8_10.spansNS} open spans, 0.5 south span) + Warehouse 11 stub
          ({warehouseConfig.warehouses.w11Stub.spansEW} × {warehouseConfig.warehouses.w11Stub.spansNS}) ·{' '}
          {layout.bays.length} generated bays
        </p>
      </header>

      <div className="workspace-grid">
        <div className="map-column">
          <section className="map-container">
            <FloorplanMap
              layout={layout}
              selectedBayId={selectedBay?.id}
              originPoint={originPoint}
              originBayId={originBay?.id}
              recommendedBayIds={recommendedBayIds}
              route={activeRoute}
              onSelectBay={handleSelectBay}
            />
          </section>

          <footer className="legend">
            {MAP_LEGEND.map((item) => (
              <div key={item.label} className="legend-item">
                <span
                  className="legend-swatch"
                  style={{
                    backgroundColor: item.fill,
                    borderColor: item.stroke,
                    borderStyle: item.dashed ? 'dashed' : 'solid',
                  }}
                />
                <span>{item.label}</span>
              </div>
            ))}
          </footer>
        </div>

        <aside className="sidebar">
          <RecommenderPanel
            layout={layout}
            originPresetId={originPresetId}
            originBayId={originBay?.id ?? null}
            patternId={patternId}
            minRequiredUnits={minRequiredUnits}
            includeOverflowEndCap={includeOverflowEndCap}
            includeHeldOverflow={includeHeldOverflow}
            recommendations={recommendations}
            selectedBayId={selectedBay?.id ?? null}
            onChangeOriginPreset={handleChangeOriginPreset}
            onClearOriginBay={() => setOriginBayId(null)}
            onChangePattern={setPatternId}
            onChangeMinRequired={setMinRequiredUnits}
            onToggleOverflowEndCap={setIncludeOverflowEndCap}
            onToggleHeldOverflow={setIncludeHeldOverflow}
            onSelectBayId={setSelectedBayId}
          />

          <BayInspector
            layout={layout}
            bay={selectedBay}
            patternId={patternId}
            includeOverflowEndCap={includeOverflowEndCap}
            originBayId={originBay?.id ?? null}
            route={activeRoute}
            onUseAsOrigin={(id) => setOriginBayId(id)}
            onClearSelection={() => setSelectedBayId(null)}
          />
        </aside>
      </div>
    </main>
  );
}

export default App;
