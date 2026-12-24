# InVictory (`v0.2.0`)

Warehouse bay-queue and proximity recommender for forklift putaway, isolated inside `./invictory/` on the `feat/invictory` branch of PaperCode.

See [../docs/v0.1-spec.md](../docs/v0.1-spec.md) for the base specification and open-span coordinate rules.

## Directory Map

```text
invictory/
├── index.html                        # Vite HTML entry
├── package.json                      # Isolated React + TS + Vite manifest (v0.2.0)
├── tsconfig.json                     # Strict TypeScript configuration
├── vite.config.ts                    # Vite build config (relative base)
├── README.md                         # This file
└── src/
    ├── main.tsx                      # React root mount
    ├── App.tsx                       # Interactive workspace state & layout
    ├── App.css                       # Responsive dark industrial layout & control styles
    ├── config/
    │   ├── map-theme.ts              # SVG scale, padding, strokes, colors, legend items
    │   └── ui-config.ts              # Origin presets, defaults, stacking order, role labels
    ├── data/
    │   └── warehouse-config.json     # Generator-driven open-span warehouse configuration
    ├── core/
    │   ├── types.ts                  # Pure TypeScript domain interfaces
    │   ├── layout.ts                 # Bay, edge-bay, and alias generator
    │   ├── routing-graph.ts          # Corridor graph construction & endpoint projection
    │   ├── routing.ts                # Legal corridor-graph Dijkstra routing & proximity ranking
    │   ├── capacity.ts               # Dynamic stacking pattern capacity calculator
    │   └── recommender.ts            # Pure proximity + capacity bay recommendation engine
    └── components/
        ├── FloorplanGrid.tsx         # Footprint, open-span grid, corridors, zones, W11 stub
        ├── FloorplanMap.tsx          # Interactive bays, highlights, origin & route overlays
        ├── RecommenderPanel.tsx      # Origin selector, bay jump, filters, ranked list
        └── BayInspector.tsx          # Bay metadata, route summary, 4-pattern capacity table
```

## Manual Commands

```powershell
cd invictory
npm install
npm run typecheck
npm run build
npm run dev
```
