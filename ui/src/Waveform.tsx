import {useMemo} from "react";

import {followPointer} from "./drag";
import {COLORS} from "./Icon";

export interface Marker {
  key: string;
  title: string;
  at: number;
  color: string;
  onMove: (at: number, preview: boolean) => void;
}

const TITLE = 90;

interface Props {
  peaks: number[];
  seconds: number;
  from: number;
  to: number;
  markers: Marker[];
  heard: number | null;
  width: number;
  height: number;
  onPick: (at: number) => void;
}

function outline(peaks: number[], width: number, height: number): string {
  const middle = height / 2;
  const points = peaks.map((peak, index) => {
    const x = ((index + 0.5) / peaks.length) * width;
    return {x: x.toFixed(1), reach: Math.max(0.5, (peak / 100) * (middle - 2))};
  });
  const upper = points.map(({x, reach}) => `${x} ${(middle - reach).toFixed(1)}`);
  const lower = points.map(({x, reach}) => `${x} ${(middle + reach).toFixed(1)}`).reverse();
  return `M${[...upper, ...lower].join("L")}Z`;
}

export default function Waveform({peaks, seconds, from, to, markers, heard, width, height, onPick}: Props) {
  const shape = useMemo(() => outline(peaks, width, height), [peaks, width, height]);
  const place = (at: number) => (at / seconds) * width;
  const within = (at: number) => Math.max(0, Math.min(seconds, at));
  return (
    <div
      className="waveform"
      style={{width, height}}
      onPointerDown={(event) => {
        const {left} = event.currentTarget.getBoundingClientRect();
        onPick(within(((event.clientX - left) / width) * seconds));
      }}
    >
      <svg width={width} height={height} viewBox={`0 0 ${width} ${height}`}>
        <path d={shape} fill={COLORS.area} />
      </svg>
      <div className="waveform-out" style={{left: 0, width: place(from)}} />
      <div className="waveform-out" style={{left: place(to), width: width - place(to)}} />
      {heard !== null && <div className="waveform-heard" style={{left: place(heard)}} />}
      {markers.map(({key, title, at, color, onMove}) => (
        <div
          key={key}
          className={place(at) > width - TITLE ? "waveform-marker last" : "waveform-marker"}
          style={place(at) > width - TITLE ? {right: Math.max(0, width - place(at) - 5)} : {left: Math.max(0, place(at) - 4)}}
          onPointerDown={(event) => {
            event.stopPropagation();
            let latest = at;
            followPointer(
              event,
              (dx) => {
                latest = within(at + (dx / width) * seconds);
                onMove(latest, true);
              },
              () => {
                if (latest !== at) onMove(latest, false);
              },
            );
          }}
        >
          <div className="waveform-line" style={{background: color}} />
          <span className="waveform-title" style={{color}}>{title}</span>
        </div>
      ))}
    </div>
  );
}
