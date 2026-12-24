import type { KeyboardEvent } from 'react';
import {
  BAY_ROLE_STYLE,
  MAP_COLORS,
  MAP_FONT,
  MAP_PADDING_SPANS,
  MAP_SCALE,
  MAP_STROKE,
} from '../config/map-theme';
import type { Bay, Point, RouteResult, WarehouseLayout } from '../core/types';
import { FloorplanGrid } from './FloorplanGrid';

export interface FloorplanMapProps {
  readonly layout: WarehouseLayout;
  readonly selectedBayId?: string;
  readonly originPoint?: Point | null;
  readonly originBayId?: string;
  readonly recommendedBayIds?: ReadonlySet<string>;
  readonly route?: RouteResult | null;
  readonly onSelectBay?: (bay: Bay) => void;
}

export function FloorplanMap({
  layout,
  selectedBayId,
  originPoint,
  originBayId,
  recommendedBayIds,
  route,
  onSelectBay,
}: FloorplanMapProps) {
  const { worldBounds, bays } = layout;

  const toSvgX = (x: number) => (x - worldBounds.xMin + MAP_PADDING_SPANS) * MAP_SCALE;
  const toSvgY = (y: number) => (worldBounds.yMax - y + MAP_PADDING_SPANS) * MAP_SCALE;

  const viewWidth = (worldBounds.xMax - worldBounds.xMin + MAP_PADDING_SPANS * 2) * MAP_SCALE;
  const viewHeight = (worldBounds.yMax - worldBounds.yMin + MAP_PADDING_SPANS * 2) * MAP_SCALE;

  const polylinePoints = (pts: readonly Point[]) =>
    pts.map((p) => `${toSvgX(p.x)},${toSvgY(p.y)}`).join(' ');

  const handleBayKeyDown = (event: KeyboardEvent<SVGGElement>, bay: Bay) => {
    if (!onSelectBay) return;
    if (event.key === 'Enter' || event.key === ' ') {
      event.preventDefault();
      onSelectBay(bay);
    }
  };

  const hasMultiPointRoute = Boolean(route && route.waypoints.length > 1);

  return (
    <svg
      className="floorplan-svg"
      viewBox={`0 0 ${viewWidth} ${viewHeight}`}
      role="img"
      aria-label="InVictory Warehouse 8, 10, and 11 interactive open-span floorplan"
    >
      <FloorplanGrid
        layout={layout}
        toSvgX={toSvgX}
        toSvgY={toSvgY}
        viewWidth={viewWidth}
        viewHeight={viewHeight}
      />

      {/* Generated bays */}
      <g>
        {bays.map((bay) => {
          const roleStyle = BAY_ROLE_STYLE[bay.role];
          const isSelected = selectedBayId === bay.id;
          const isOriginBay = originBayId === bay.id;
          const isRecommended = recommendedBayIds?.has(bay.id) ?? false;

          const x = toSvgX(bay.bounds.xMin);
          const y = toSvgY(bay.bounds.yMax);
          const w = (bay.bounds.xMax - bay.bounds.xMin) * MAP_SCALE;
          const h = (bay.bounds.yMax - bay.bounds.yMin) * MAP_SCALE;

          const stroke = isSelected
            ? MAP_COLORS.baySelectedStroke
            : isOriginBay
              ? MAP_COLORS.originBayStroke
              : isRecommended
                ? MAP_COLORS.recommendedStroke
                : bay.isEndBay
                  ? MAP_COLORS.endBayAccent
                  : roleStyle.stroke;

          const strokeWidth = isSelected || isOriginBay
            ? MAP_STROKE.baySelected
            : isRecommended
              ? MAP_STROKE.bayRecommended
              : MAP_STROKE.bay;

          const compact = h < 20 || w < 28;
          const label = bay.aliases.length > 0 ? `${bay.id}/${bay.aliases[0]}` : bay.id;
          const titleText = `${label} · ${bay.role}${bay.isEndBay ? ' · end bay (+4 ext.)' : ''}${
            bay.notes ? ` · ${bay.notes}` : ''
          }`;

          return (
            <g
              key={bay.id}
              className="bay-node"
              tabIndex={onSelectBay ? 0 : undefined}
              role={onSelectBay ? 'button' : undefined}
              aria-label={`Bay ${titleText}`}
              aria-pressed={onSelectBay ? isSelected : undefined}
              onClick={onSelectBay ? () => onSelectBay(bay) : undefined}
              onKeyDown={(e) => handleBayKeyDown(e, bay)}
              style={onSelectBay ? { cursor: 'pointer' } : undefined}
            >
              <title>{titleText}</title>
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

      {/* Active route polyline */}
      {hasMultiPointRoute && route && (
        <g pointerEvents="none">
          <polyline
            points={polylinePoints(route.waypoints)}
            fill="none"
            stroke={MAP_COLORS.routeStroke}
            strokeWidth={MAP_STROKE.route}
            strokeLinecap="round"
            strokeLinejoin="round"
          />
          <circle
            cx={toSvgX(route.originPoint.x)}
            cy={toSvgY(route.originPoint.y)}
            r={MAP_STROKE.routeMarkerRadius}
            fill={MAP_COLORS.originMarker}
            stroke={MAP_COLORS.background}
            strokeWidth={1.5}
          />
          <circle
            cx={toSvgX(route.destinationPoint.x)}
            cy={toSvgY(route.destinationPoint.y)}
            r={MAP_STROKE.routeMarkerRadius}
            fill={MAP_COLORS.endBayAccent}
            stroke={MAP_COLORS.background}
            strokeWidth={1.5}
          />
        </g>
      )}

      {/* Standalone origin marker when no multi-point route is drawn */}
      {!hasMultiPointRoute && originPoint && (
        <g pointerEvents="none">
          <circle
            cx={toSvgX(originPoint.x)}
            cy={toSvgY(originPoint.y)}
            r={MAP_STROKE.routeMarkerRadius}
            fill={MAP_COLORS.originMarker}
            stroke={MAP_COLORS.background}
            strokeWidth={1.5}
          />
        </g>
      )}
    </svg>
  );
}
