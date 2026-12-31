import type {MarkerGroup, MarkerKind, MarkerRow, OpenMarker} from "../state/protocol";
import MarkerIcon from "./MarkerIcon";

export const MARKERS_APART = 40;
const SIZE = 26;
const CHOSEN_SIZE = 34;
const NAME_WIDTH = 260;

type Along = (meters: number) => number;

interface Props {
  groups: MarkerGroup[];
  kinds: MarkerKind[];
  chosen: OpenMarker | null;
  pointed: MarkerGroup | null;
  toLeft: Along;
  toTop: Along;
  width: number;
  height: number;
}

const asGroup = (marker: OpenMarker): MarkerGroup => {
  const [x, , z] = marker.position;
  return {...marker, count: 1, around: [x, z, x, z]};
};

export function markerAt(groups: MarkerGroup[], chosen: OpenMarker | null, x: number, y: number, toLeft: Along, toTop: Along): MarkerGroup | null {
  const isUnder = ({position}: MarkerRow, size: number) => Math.hypot(toLeft(position[0]) - x, toTop(position[2]) - y) <= size / 2;
  if (chosen !== null && isUnder(chosen, CHOSEN_SIZE)) return asGroup(chosen);
  return groups.find((group) => isUnder(group, SIZE)) ?? null;
}

const countText = (count: number) => (count < 1000 ? `${count}` : `${(count / 1000).toFixed(1)}k`);

export default function MapMarkers({groups, kinds, chosen, pointed, toLeft, toTop, width, height}: Props) {
  const placed = ({position}: MarkerRow, size: number) => ({left: Math.round(toLeft(position[0]) - size / 2), top: Math.round(toTop(position[2]) - size / 2)});
  const isInside = ({left, top}: {left: number; top: number}) => left > -SIZE && top > -SIZE && left < width && top < height;
  const chosenKind = chosen === null ? undefined : kinds[chosen.kind];
  const nameOf = (group: MarkerGroup) => (group.count > 1 ? `${group.title} and ${(group.count - 1).toLocaleString()} more` : group.title);
  return (
    <>
      {groups.map((group) => {
        const kind = kinds[group.kind];
        const place = placed(group, SIZE);
        if (kind === undefined || !isInside(place)) return null;
        return (
          <div key={group.marker} className="map-marker" style={place}>
            <MarkerIcon kind={kind} row={group} size={SIZE} />
            {group.count > 1 && <span className="map-marker-count">{countText(group.count)}</span>}
          </div>
        );
      })}
      {chosen !== null && chosenKind !== undefined && (
        <div className="map-marker" style={placed(chosen, CHOSEN_SIZE)}>
          <MarkerIcon kind={chosenKind} row={chosen} size={CHOSEN_SIZE} isChosen />
        </div>
      )}
      {pointed !== null && (
        <div className="map-marker-name" style={{left: Math.min(Math.round(toLeft(pointed.position[0]) + SIZE * 0.7), width - NAME_WIDTH), top: Math.round(toTop(pointed.position[2]) - SIZE / 2)}}>
          <span>{nameOf(pointed)}</span>
          {pointed.count === 1 && <span className="quiet">{kinds[pointed.kind]?.title ?? ""}</span>}
        </div>
      )}
    </>
  );
}
