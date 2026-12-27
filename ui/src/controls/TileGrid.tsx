import {useState, type ReactNode} from "react";

import Icon, {tint, type IconName} from "./Icon";

const TILE_WIDTH = 128;
const TILE_HEIGHT = 100;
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
  tiles: T[];
  marked: string | null;
  current: string;
  width: number;
  height: number;
  empty: ReactNode;
  onPick: (tile: T) => void;
  onUse: (tile: T) => void;
  onGrab: (tile: T, event: {clientX: number; clientY: number}) => void;
}

export default function TileGrid<T extends Tile>({tiles, marked, current, width, height, empty, onPick, onUse, onGrab}: Props<T>) {
  const [top, setTop] = useState(0);
  const across = Math.max(1, Math.floor((width - EDGE - SCROLLBAR) / TILE_WIDTH));
  const firstRow = Math.max(0, Math.floor(top / TILE_HEIGHT) - 1);
  const lastRow = Math.ceil((top + height) / TILE_HEIGHT) + 1;
  const tileWidth = Math.floor((width - EDGE - SCROLLBAR) / across);
  if (tiles.length === 0) return empty;

  return (
    <div className="list" style={{height}} onScroll={(event) => setTop(event.scrollTop)}>
      <div style={{height: Math.ceil(tiles.length / across) * TILE_HEIGHT, position: "relative", flexShrink: 0}}>
        {tiles.slice(firstRow * across, lastRow * across).map((tile, index) => {
          const at = firstRow * across + index;
          const {key, title, note, icon, color, picture} = tile;
          return (
            <div
              key={key}
              className={key === marked ? "tile marked" : "tile"}
              style={{left: EDGE + (at % across) * tileWidth, top: Math.floor(at / across) * TILE_HEIGHT, width: tileWidth - GAP}}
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
