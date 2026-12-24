# InVictory (`v0.1.0`)

Warehouse bay-queue and proximity recommender for forklift putaway, isolated inside `./invictory/` on the `feat/invictory-v0.1` branch of PaperCode.

See [../docs/v0.1-spec.md](../docs/v0.1-spec.md) for the full `v0.1.0` specification and open-span coordinate rules.

## Directory Map

```text
invictory/
├── index.html                        # Vite HTML entry
├── package.json                      # Isolated React + TS + Vite manifest (v0.1.0)
├── tsconfig.json                     # Strict TypeScript configuration
├── vite.config.ts                    # Vite build config (relative base)
├── README.md                         # This file
└── src/
    ├── main.tsx                      # React root mount
    ├── App.tsx                       # Minimal shell rendering FloorplanMap & legend
    ├── App.css                       # Minimal layout and legend styling
    ├── config/
    │   └── map-theme.ts              # SVG scale, padding, strokes, colors, legend items
    ├── data/
    │   └── warehouse-config.json     # Generator-driven open-span warehouse configuration
    ├── core/
    │   ├── types.ts                  # Pure TypeScript domain interfaces
    │   ├── layout.ts                 # Bay, edge-bay, and alias generator
    │   ├── routing.ts                # Legal corridor-graph Dijkstra routing & proximity ranking
    │   └── capacity.ts               # Dynamic stacking pattern capacity calculator
    └── components/
        └── FloorplanMap.tsx          # Data-driven SVG floorplan viewer
```

## Manual Commands

```powershell
cd invictory
npm install
npm run typecheck
npm run build
npm run dev
```
