import {
  BAY_ROLE_STYLE,
  MAP_COLORS,
  MAP_FONT,
  MAP_PADDING_SPANS,
  MAP_SCALE,
  MAP_STROKE,
  ZONE_ROLE_STYLE,
} from '../config/map-theme';
import type { Bay, Point, RouteResult, WarehouseLayout } from '../core/types';

export interface FloorplanMapProps {
  readonly layout: WarehouseLayout;
  readonly selectedBayId?: string;
  readonly route?: RouteResult | null;
  readonly onSelectBay?: (bay: Bay) => void;
}

export function FloorplanMap({
  layout,
  selectedBayId,
  route,
  onSelectBay,
}: FloorplanMapProps) {
  const { config, worldBounds, bays } = layout;
  const main = config.warehouses.w8_10;
  const stub = config.warehouses.w11Stub;

  const toSvgX = (x: number) => (x - worldBounds.xMin + MAP_PADDING_SPANS) * MAP_SCALE;
  const toSvgY = (y: number) => (worldBounds.yMax - y + MAP_PADDING_SPANS) * MAP_SCALE;

  const viewWidth = (worldBounds.xMax - worldBounds.xMin + MAP_PADDING_SPANS * 2) * MAP_SCALE;
  const viewHeight = (worldBounds.yMax - worldBounds.yMin + MAP_PADDING_SPANS * 2) * MAP_SCALE;

  const polygonPoints = (pts: ReadonlyArray<readonly [number, number]>) =>
    pts.map(([x, y]) => `${toSvgX(x)},${toSvgY(y)}`).join(' ');

  const polylinePoints = (pts: readonly Point[]) =>
    pts.map((p) => `${toSvgX(p.x)},${toSvgY(p.y)}`).join(' ');

  const yTicks: number[] = [main.southShortSpan.yStart, main.southShortSpan.yEnd];
  for (let y = main.southShortSpan.yEnd + 1; y <= main.spansNS + 1e-6; y += 1) {
    yTicks.push(y);
  }

  const compassX = toSvgX(stub.bounds.xMax - 1.2);
  const compassY = toSvgY(main.spansNS - 1.3);

  return (
    <svg
      className="floorplan-svg"
      viewBox={`0 0 ${viewWidth} ${viewHeight}`}
      role="img"
      aria-label="InVictory Warehouse 8, 10, and 11 open-span floorplan"
    >
      <rect x={0} y={0} width={viewWidth} height={viewHeight} fill={MAP_COLORS.background} />

      {/* Warehouses 8 & 10 footprint with NE chamfer */}
      <polygon
        points={polygonPoints(main.footprintPolygon)}
        fill={MAP_COLORS.warehouseFill}
        stroke={MAP_COLORS.warehouseStroke}
        strokeWidth={MAP_STROKE.wall}
      />

      {/* Short 0.5 south span band */}
      <rect
        x={toSvgX(0)}
        y={toSvgY(main.southShortSpan.yEnd)}
        width={main.spansEW * MAP_SCALE}
        height={(main.southShortSpan.yEnd - main.southShortSpan.yStart) * MAP_SCALE}
        fill={MAP_COLORS.shortSpanFill}
        stroke={MAP_COLORS.shortSpanStroke}
        strokeWidth={MAP_STROKE.gridShort}
        strokeDasharray="4 3"
      />

      {/* Open-span grid (X: 0..14, Y: 0, 0.5, 1.5..10.5) */}
      <g>
        {Array.from({ length: main.spansEW + 1 }, (_, x) => (
          <line
            key={`gx-${x}`}
            x1={toSvgX(x)}
            y1={toSvgY(0)}
            x2={toSvgX(x)}
            y2={toSvgY(x <= 11 ? main.spansNS : main.spansNS - (x - 11))}
            stroke={MAP_COLORS.gridLine}
            strokeWidth={MAP_STROKE.grid}
          />
        ))}
        {yTicks.map((y) => {
          const xMaxAtY = y <= 7.5 ? main.spansEW : main.spansEW - (y - 7.5);
          return (
            <line
              key={`gy-${y}`}
              x1={toSvgX(0)}
              y1={toSvgY(y)}
              x2={toSvgX(xMaxAtY)}
              y2={toSvgY(y)}
              stroke={y === main.southShortSpan.yEnd ? MAP_COLORS.shortSpanStroke : MAP_COLORS.gridLine}
              strokeWidth={MAP_STROKE.grid}
            />
          );
        })}
      </g>

      {/* Warehouse 11 placeholder stub (East side, flush south) */}
      <g>
        <rect
          x={toSvgX(stub.bounds.xMin)}
          y={toSvgY(stub.bounds.yMax)}
          width={(stub.bounds.xMax - stub.bounds.xMin) * MAP_SCALE}
          height={(stub.bounds.yMax - stub.bounds.yMin) * MAP_SCALE}
          fill={MAP_COLORS.stubFill}
          stroke={MAP_COLORS.stubStroke}
          strokeWidth={MAP_STROKE.stub}
          strokeDasharray="8 5"
        />
        <text
          x={toSvgX((stub.bounds.xMin + stub.bounds.xMax) / 2)}
          y={toSvgY((stub.bounds.yMin + stub.bounds.yMax) / 2) - 6}
          fill={MAP_COLORS.textPrimary}
          fontSize={MAP_FONT.stubTitle}
          textAnchor="middle"
          fontWeight={600}
        >
          {stub.label}
        </text>
        <text
          x={toSvgX((stub.bounds.xMin + stub.bounds.xMax) / 2)}
          y={toSvgY((stub.bounds.yMin + stub.bounds.yMax) / 2) + 12}
          fill={MAP_COLORS.textMuted}
          fontSize={MAP_FONT.stubSub}
          textAnchor="middle"
        >
          {stub.spansEW} × {stub.spansNS} spans · mapping deferred
        </text>
      </g>

      {/* Corridors & drive aisles */}
      <g>
        {config.corridors.map((c) => {
          const isDriveAisle = c.orientation === 'vertical' && c.id.startsWith('aisle-');
          const fill = isDriveAisle ? MAP_COLORS.driveAisleFill : MAP_COLORS.corridorFill;
          const stroke = isDriveAisle ? MAP_COLORS.driveAisleStroke : MAP_COLORS.corridorStroke;
          const x = toSvgX(c.bounds.xMin);
          const y = toSvgY(c.bounds.yMax);
          const w = (c.bounds.xMax - c.bounds.xMin) * MAP_SCALE;
          const h = (c.bounds.yMax - c.bounds.yMin) * MAP_SCALE;
          const cx = x + w / 2;
          const cy = y + h / 2;
          return (
            <g key={c.id}>
              <rect x={x} y={y} width={w} height={h} fill={fill} stroke={stroke} strokeWidth={MAP_STROKE.bay} />
              <text
                x={cx}
                y={cy}
                fill={MAP_COLORS.textPrimary}
                fontSize={MAP_FONT.aisleLabel}
                textAnchor="middle"
                dominantBaseline="central"
                transform={c.orientation === 'vertical' ? `rotate(-90 ${cx} ${cy})` : undefined}
              >
                {c.label}
              </text>
            </g>
          );
        })}
      </g>

      {/* NE non-storage / support zones */}
      <g>
        {config.nonStorageZones.map((zone) => {
          const style = ZONE_ROLE_STYLE[zone.role];
          const avgX = zone.polygon.reduce((acc, [x]) => acc + x, 0) / zone.polygon.length;
          const avgY = zone.polygon.reduce((acc, [, y]) => acc + y, 0) / zone.polygon.length;
          return (
            <g key={zone.id}>
              <title>{zone.label}</title>
              <polygon
                points={polygonPoints(zone.polygon)}
                fill={style.fill}
                stroke={style.stroke}
                strokeWidth={MAP_STROKE.zone}
              />
              <text
                x={toSvgX(avgX)}
                y={toSvgY(avgY)}
                fill={style.text}
                fontSize={MAP_FONT.zoneLabel}
                textAnchor="middle"
                dominantBaseline="central"
                fontWeight={600}
              >
                {zone.id}
              </text>
            </g>
          );
        })}
      </g>

      {/* Generated bays */}
      <g>
        {bays.map((bay) => {
          const roleStyle = BAY_ROLE_STYLE[bay.role];
          const isSelected = selectedBayId === bay.id;
          const x = toSvgX(bay.bounds.xMin);
          const y = toSvgY(bay.bounds.yMax);
          const w = (bay.bounds.xMax - bay.bounds.xMin) * MAP_SCALE;
          const h = (bay.bounds.yMax - bay.bounds.yMin) * MAP_SCALE;
          const stroke = isSelected
            ? MAP_COLORS.baySelectedStroke
            : bay.isEndBay
              ? MAP_COLORS.endBayAccent
              : roleStyle.stroke;
          const strokeWidth = isSelected ? MAP_STROKE.baySelected : MAP_STROKE.bay;
          const compact = h < 20 || w < 28;
          const label = bay.aliases.length > 0 ? `${bay.id}/${bay.aliases[0]}` : bay.id;
          return (
            <g
              key={bay.id}
              className="bay-node"
              onClick={onSelectBay ? () => onSelectBay(bay) : undefined}
              style={onSelectBay ? { cursor: 'pointer' } : undefined}
            >
              <title>
                {label} · role: {bay.role}
                {bay.isEndBay ? ' · end bay (+4 ext.)' : ''}
                {bay.notes ? ` · ${bay.notes}` : ''}
              </title>
              <rect x={x} y={y} width={w} height={h} fill={roleStyle.fill} stroke={stroke} strokeWidth={strokeWidth} />
              <text
                x={x + w / 2}
                y={y + h / 2}
                fill={roleStyle.text}
                fontSize={compact ? MAP_FONT.bayLabelCompact : MAP_FONT.bayLabel}
                textAnchor="middle"
                dominantBaseline="central"
              >
                {label}
              </text>
            </g>
          );
        })}
      </g>

      {/* Optional route overlay */}
      {route && route.waypoints.length > 1 && (
        <g>
          <polyline
            points={polylinePoints(route.waypoints)}
            fill="none"
            stroke={MAP_COLORS.routeStroke}
            strokeWidth={MAP_STROKE.route}
            strokeLinecap="round"
            strokeLinejoin="round"
          />
          <circle cx={toSvgX(route.originPoint.x)} cy={toSvgY(route.originPoint.y)} r={5} fill={MAP_COLORS.routeNode} />
          <circle
            cx={toSvgX(route.destinationPoint.x)}
            cy={toSvgY(route.destinationPoint.y)}
            r={5}
            fill={MAP_COLORS.endBayAccent}
          />
        </g>
      )}

      {/* Axis span labels */}
      <g fill={MAP_COLORS.textMuted} fontSize={MAP_FONT.axisLabel}>
        {Array.from({ length: main.spansEW + 1 }, (_, x) => (
          <text key={`ax-${x}`} x={toSvgX(x)} y={toSvgY(0) + 18} textAnchor="middle">
            {x}
          </text>
        ))}
        {yTicks.map((y) => (
          <text key={`ay-${y}`} x={toSvgX(0) - 10} y={toSvgY(y)} textAnchor="end" dominantBaseline="central">
            {y}
          </text>
        ))}
      </g>

      {/* Compass */}
      <g transform={`translate(${compassX}, ${compassY})`} fill={MAP_COLORS.textPrimary} fontSize={MAP_FONT.compass}>
        <line x1={0} y1={-16} x2={0} y2={16} stroke={MAP_COLORS.textMuted} strokeWidth={1.2} />
        <line x1={-16} y1={0} x2={16} y2={0} stroke={MAP_COLORS.textMuted} strokeWidth={1.2} />
        <text x={0} y={-22} textAnchor="middle" fontWeight={700}>N</text>
        <text x={0} y={29} textAnchor="middle">S</text>
        <text x={24} y={4} textAnchor="middle">E</text>
        <text x={-24} y={4} textAnchor="middle">W</text>
      </g>
    </svg>
  );
}
