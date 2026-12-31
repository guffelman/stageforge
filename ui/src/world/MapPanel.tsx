import {useEffect, useMemo, useState} from "react";

import {followPointer} from "../controls/drag";
import Empty from "../controls/Empty";
import Icon, {COLORS, type IconName} from "../controls/Icon";
import type {PanelProps} from "../controls/panel";
import {Tip, useTip} from "../controls/Tip";
import type {MapTiles, MarkerGroup, Send, WorldMap} from "../state/protocol";
import {useLatest} from "../state/store";
import {countOf} from "./looks";
import MapAreas, {areaAt, namedAreas} from "./MapAreas";
import MapMarkers, {MARKERS_APART, markerAt} from "./MapMarkers";
import MapPictures from "./MapPictures";
import MapShapesView from "./MapShapesView";
import MarkersHere from "./MarkersHere";
import {boxOf, clampView, closestScale, shapeAt, type MapSize, type MapView, type Square, type Wanted, wantedTiles, wholeView, zoomAt} from "./mapView";

const SETTLE = 90;
const MOVED = 4;
const WHEEL = 0.002;
const STEP = 1.6;
const LOCAL = 0.35;
const FULL_TURN = 180 / Math.PI;
const EYE = 34;
const AROUND = 1.5;
const ROOM = 0.8;

let kept: {square: Square; view: MapView} | null = null;

const sameSquare = (a: Square, b: Square) => a.x === b.x && a.z === b.z && a.size === b.size;

function useMapView(map: WorldMap, square: Square, size: MapSize) {
  const [view, setView] = useState(() => (kept !== null && sameSquare(kept.square, square) ? kept.view : wholeView(square, size)));
  const move = (next: MapView) => {
    const fitted = clampView(next, map, square, size);
    kept = {square, view: fitted};
    setView(fitted);
  };
  return {view, move};
}

function useAsked({tiles, onScreen}: Wanted, view: MapView, size: MapSize, showsShapes: boolean, send: Send) {
  const key = tiles.join(" ");
  useEffect(() => {
    const {west, north, east, south} = boxOf(view, size);
    const timer = setTimeout(() => send({type: "mapView", tiles, onScreen, box: showsShapes ? [west, north, east, south] : null}), SETTLE);
    return () => clearTimeout(timer);
  }, [key, showsShapes, showsShapes ? view : null, size.width, size.height]);
  useEffect(() => () => send({type: "mapView", tiles: [], onScreen: 0, box: null}), [send]);
}

function useAskedMarkers(view: MapView, size: MapSize, showsMarkers: boolean, send: Send) {
  useEffect(() => {
    if (!showsMarkers) return;
    const timer = setTimeout(() => {
      const {west, north, east, south} = boxOf(view, {width: size.width * AROUND, height: size.height * AROUND});
      send({type: "markerView", box: [west, north, east, south], apart: MARKERS_APART / view.scale});
    }, SETTLE);
    return () => clearTimeout(timer);
  }, [showsMarkers, view, size.width, size.height]);
  useEffect(() => () => send({type: "markerView", box: null, apart: 1}), [send]);
}

function Eye({left, top, yaw}: {left: number; top: number; yaw: number}) {
  return (
    <svg className="map-eye" width={EYE} height={EYE} viewBox="-17 -17 34 34" style={{left: left - EYE / 2, top: top - EYE / 2}}>
      <g transform={`rotate(${-yaw * FULL_TURN})`}>
        <path d="M0 0L-10 -15L10 -15Z" fill={COLORS.white} fillOpacity={0.35} />
        <path d="M0 -8L5.5 6L0 3L-5.5 6Z" fill={COLORS.arrival} stroke="#0a0b0d" strokeWidth={1.4} strokeLinejoin="round" />
      </g>
    </svg>
  );
}

const percentOf = (share: number) => `Drawing the map, ${Math.floor(share * 100)}%`;

function MapProgress({share, waiting, failed, missing, problem}: MapTiles) {
  const {tip, tipProps} = useTip();
  return (
    <>
      {share < 1 ? <span>{percentOf(share)}</span> : waiting > 0 && <span className="quiet">Drawing</span>}
      {failed > 0 && <span className="quiet map-problem" {...tipProps(problem)}>{`${countOf(failed, "square")} could not be drawn`}</span>}
      {missing > 0 && <span className="quiet map-problem" {...tipProps(problem)}>{`${countOf(missing, "model")} could not be read`}</span>}
      <Tip tip={tip} />
    </>
  );
}

function OpenMap({square, width, height, send}: PanelProps & {square: Square}) {
  const map = useLatest("map");
  const progress = useLatest("tiles");
  const {tiles, share} = progress;
  const mapShapes = useLatest("mapShapes");
  const {layers} = useLatest("layers");
  const {shape} = useLatest("shape");
  const {kinds, reading} = useLatest("markers");
  const {groups} = useLatest("mapMarkers");
  const {marker: chosen} = useLatest("marker");
  const {areas} = useLatest("areas");
  const {area: chosenArea} = useLatest("area");
  const {borders} = useLatest("borders");
  const [here, setHere] = useState<MarkerGroup | null>(null);
  const {position, yaw} = useLatest("eye");
  const {view, move} = useMapView(map, square, {width, height});
  const [point, setPoint] = useState<{x: number; y: number} | null>(null);
  const {tip, tipProps} = useTip();
  const showsShapes = layers.some(({on}) => on);
  const focus = useMemo(
    () => ({x: view.x + ((point?.x ?? width / 2) - width / 2) / view.scale, z: view.z + ((point?.y ?? height / 2) - height / 2) / view.scale}),
    [view, width, height],
  );
  const wanted = useMemo(() => wantedTiles(view, map, square, {width, height}, focus), [view, map, square, width, height, focus]);
  useAsked(wanted, view, {width, height}, showsShapes, send);
  useAskedMarkers(view, {width, height}, kinds.length > 0, send);

  const {west, north} = boxOf(view, {width, height});
  const toLeft = (x: number) => (x - west) * view.scale;
  const toTop = (z: number) => (z - north) * view.scale;
  const across = Math.round(square.size * view.scale);

  const openMarker = (group: MarkerGroup) => {
    if (group.count === 1) return send({type: "selectMarker", marker: group.marker});
    const [from, up, to, down] = group.around;
    const fits = Math.min((width * ROOM) / Math.max(to - from, 1), (height * ROOM) / Math.max(down - up, 1));
    const closest = closestScale(map, square);
    if (Math.max(to - from, down - up) * closest < MARKERS_APART) return setHere(group);
    move({x: (from + to) / 2, z: (up + down) / 2, scale: Math.min(closest, Math.max(fits, view.scale * STEP))});
  };
  const named = useMemo(() => namedAreas(areas, groups, view, {width, height}), [areas, groups, view, width, height]);
  const pointed = point === null ? null : markerAt(groups, chosen, point.x, point.y, toLeft, toTop);

  const press = (event: {clientX: number; clientY: number; currentTarget: {getBoundingClientRect: () => {left: number; top: number}}}) => {
    const {left, top} = event.currentTarget.getBoundingClientRect();
    const x = west + (event.clientX - left) / view.scale;
    const z = north + (event.clientY - top) / view.scale;
    let moved = false;
    followPointer(
      event,
      (dx, dy) => {
        moved ||= Math.hypot(dx, dy) > MOVED;
        if (moved) move({...view, x: view.x - dx / view.scale, z: view.z - dy / view.scale});
      },
      () => {
        if (moved) return;
        setHere(null);
        const marker = markerAt(groups, chosen, event.clientX - left, event.clientY - top, toLeft, toTop);
        if (marker !== null) return openMarker(marker);
        const area = areaAt(named, event.clientX - left, event.clientY - top);
        if (area !== null) return send({type: "selectArea", area});
        const hit = shapeAt(mapShapes, x, z, view.scale);
        send(hit === null ? {type: "goAbove", x, z} : {type: "selectShape", ...hit});
      },
    );
  };
  const button = (icon: IconName, title: string, onClick: () => void) => (
    <button key={icon} className="view-button" {...tipProps(title)} onClick={onClick}>
      <Icon name={icon} size={14} />
    </button>
  );

  return (
    <div className="map" style={{width, height}}>
      <div
        className="map-ground"
        style={{width, height}}
        onPointerDown={press}
        onPointerMove={({clientX, clientY, currentTarget}) => {
          const {left, top} = currentTarget.getBoundingClientRect();
          setPoint({x: clientX - left, y: clientY - top});
        }}
        onPointerLeave={() => setPoint(null)}
        onWheel={(event) => {
          const {left, top} = event.currentTarget.getBoundingClientRect();
          move(zoomAt(view, Math.exp(-event.deltaY * WHEEL), event.clientX - left - width / 2, event.clientY - top - height / 2, closestScale(map, square)));
        }}
      >
        {tiles.length === 0 && share < 1 && <Empty icon="map" text={percentOf(share)} height={height} />}
        <div className="map-pictures" style={{left: Math.round(toLeft(square.x)), top: Math.round(toTop(square.z)), width: across, height: across}}>
          <MapPictures tiles={tiles} sea={map.sea} square={square} scale={view.scale} />
        </div>
        {showsShapes && !mapShapes.isTooWide && (
          <svg className="map-shapes" width={width} height={height} viewBox={`${west - square.x} ${north - square.z} ${width / view.scale} ${height / view.scale}`}>
            {mapShapes.layers.map(({layer, color, shapes}) => (
              <MapShapesView
                key={layer}
                shapes={shapes}
                chosen={shape?.layer === layer ? shape.id : null}
                color={color}
                left={square.x}
                top={square.z}
                scale={view.scale}
              />
            ))}
          </svg>
        )}
        <MapAreas areas={areas} named={named} borders={borders} chosen={chosenArea} view={view} square={square} width={width} height={height} />
        <MapMarkers groups={groups} kinds={kinds} chosen={chosen} pointed={pointed} toLeft={toLeft} toTop={toTop} width={width} height={height} />
        {position !== null && <Eye left={toLeft(position[0])} top={toTop(position[2])} yaw={yaw} />}
      </div>
      {here !== null && <MarkersHere group={here} kinds={kinds} left={toLeft(here.position[0])} top={toTop(here.position[2])} width={width} height={height} onClose={() => setHere(null)} send={send} />}
      <div className="map-tools">
        {button("add", "Closer", () => move({...view, scale: view.scale * STEP}))}
        {button("less", "Farther", () => move({...view, scale: view.scale / STEP}))}
        {position !== null && button("arrival", "Where I am", () => move({x: position[0], z: position[2], scale: Math.max(view.scale, LOCAL)}))}
        {areas.length > 0 && button("area", borders === null ? "Show the borders" : "Hide the borders", () => send({type: "showBorders", on: borders === null}))}
        {button("map", "The whole map", () => move(wholeView(square, {width, height})))}
      </div>
      <div className="map-foot">
        {point !== null && <span>{`${Math.round(west + point.x / view.scale)}, ${Math.round(north + point.y / view.scale)}`}</span>}
        <MapProgress {...progress} />
        {reading && <span className="quiet">Reading the markers</span>}
        {showsShapes && mapShapes.isTooWide && <span className="quiet">Zoom in to see the layers</span>}
        <span className="quiet">Click to go there</span>
      </div>
      <Tip tip={tip} />
    </div>
  );
}

export default function MapPanel(props: PanelProps) {
  const {square} = useLatest("map");
  if (square === null) return <Empty icon="map" text="Open a world to see its map" height={props.height} />;
  return <OpenMap key={`${square.x} ${square.z} ${square.size}`} square={square} {...props} />;
}
