import { useMemo } from 'react';
import { FloorplanMap } from './components/FloorplanMap';
import { MAP_LEGEND } from './config/map-theme';
import { generateWarehouseLayout } from './core/layout';
import type { WarehouseConfig } from './core/types';
import rawWarehouseConfig from './data/warehouse-config.json';
import './App.css';

const warehouseConfig = rawWarehouseConfig as unknown as WarehouseConfig;

export function App() {
  const layout = useMemo(() => generateWarehouseLayout(warehouseConfig), []);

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

      <section className="map-container">
        <FloorplanMap layout={layout} />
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
    </main>
  );
}

export default App;
