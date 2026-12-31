import {useEffect, useState, type ReactNode} from "react";

import Icon, {tint, type IconName} from "./Icon";
import {rowsOf, type Rows} from "./rows";

const TILE_WIDTH = 128;
const TILE_HEIGHT = 100;
const TALL_HEIGHT = 144;
const GAP = 8;
const EDGE = 12;
const SCROLLBAR = 8;

export interface Tile {
  key: string;
  title: string;
  note: string;
  icon: IconName;
  color: string;
  picture?: string | null;
}

interface Props<T extends Tile> {
  tiles: readonly T[] | Rows<T>;
  marked: string | null;
  current: string;
  width: number;
  height: number;
  tall?: boolean;
  empty: ReactNode;
  onPick: (tile: T) => void;
  onUse: (tile: T) => void;
  onGrab: (tile: T, event: {clientX: number; clientY: number}) => void;
}

export default function TileGrid<T extends Tile>({tiles, marked, current, width, height, tall = false, empty, onPick, onUse, onGrab}: Props<T>) {
  const source = "total" in tiles ? tiles : rowsOf(tiles);
  const [top, setTop] = useState(0);
  const step = tall ? TALL_HEIGHT : TILE_HEIGHT;
  const across = Math.max(1, Math.floor((width - EDGE - SCROLLBAR) / TILE_WIDTH));
  const firstRow = Math.max(0, Math.floor(top / step) - 1);
  const lastRow = Math.ceil((top + height) / step) + 1;
  const tileWidth = Math.floor((width - EDGE - SCROLLBAR) / across);
  const first = firstRow * across;
  const last = Math.min(source.total, lastRow * across);
  useEffect(() => source.want(first, last), [first, last]);
  if (source.total === 0) return empty;

  return (
    <div className="list" style={{height}} onScroll={(event) => setTop(event.scrollTop)}>
      <div style={{height: Math.ceil(source.total / across) * step, position: "relative", flexShrink: 0}}>
        {Array.from({length: Math.max(0, last - first)}, (_, index) => {
          const at = first + index;
          const tile = source.at(at);
          if (tile === undefined) return null;
          const {key, title, note, icon, color, picture} = tile;
          return (
            <div
              key={key}
              className={`tile${tall ? " tall" : ""}${key === marked ? " marked" : ""}`}
              style={{left: EDGE + (at % across) * tileWidth, top: Math.floor(at / across) * step, width: tileWidth - GAP}}
              onPointerDown={(event) => onGrab(tile, event)}
              onClick={() => onPick(tile)}
              onDoubleClick={() => onUse(tile)}
            >
              <div className="tile-view">
                {picture ? (
                  <img className="tile-picture" src={picture} />
                ) : (
                  <div className="tile-shade" style={{background: tint(color)}}>
                    <Icon name={icon} size={24} color={color} />
                  </div>
                )}
              </div>
              <div className="tile-strip" style={{background: color}} />
              <div className="tile-about">
                <span className="tile-name">{title}</span>
                <span className="tile-note">{note}</span>
              </div>
              {key === current && <span className="tile-badge">Open</span>}
            </div>
          );
        })}
      </div>
    </div>
  );
}
