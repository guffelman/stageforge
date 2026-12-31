import {memo} from "react";

import type {MapTile, WorldMap} from "../state/protocol";
import {pictureOf} from "./looks";
import type {Square} from "./mapView";

interface Props {
  tiles: MapTile[];
  sea: WorldMap["sea"];
  square: Square;
  scale: number;
}

export default memo(function MapPictures({tiles, sea, square, scale}: Props) {
  const toLeft = (x: number) => Math.round((x - square.x) * scale);
  const toTop = (z: number) => Math.round((z - square.z) * scale);
  const spread = ({x, z, size}: Square) => {
    const [left, top] = [toLeft(x), toTop(z)];
    return {left, top, width: toLeft(x + size) - left, height: toTop(z + size) - top};
  };
  const placed = ({level, x, y}: MapTile) => {
    const side = square.size / 2 ** level;
    return spread({x: square.x + x * side, z: square.z + y * side, size: side});
  };
  return (
    <>
      {sea !== null && <img className="map-tile" src={pictureOf(sea.file)} style={spread(sea)} />}
      {tiles.map((tile) => (
        <img key={`${tile.level} ${tile.x} ${tile.y}`} className="map-tile" src={pictureOf(tile.file)} style={placed(tile)} />
      ))}
    </>
  );
});
