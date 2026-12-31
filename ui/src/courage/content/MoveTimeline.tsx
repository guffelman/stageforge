import {useEffect, useState} from "react";

import {followPointer} from "../../controls/drag";
import {COLORS} from "../../controls/Icon";
import type {Blade, CreatureMove, Send, Swing} from "../../state/protocol";
import {useLatest} from "../../state/store";

const SHORTEST = 0.01;
const EDGE = 6;
const BURIED = -60;

interface Props {
  move: CreatureMove;
  blade: Blade;
  width: number;
  height: number;
  send: Send;
}

const within = (share: number) => Math.max(0, Math.min(1, share));

function Needle({frames, width}: {frames: number; width: number}) {
  const {frame} = useLatest("moveFrame");
  return <div className="waveform-heard" style={{left: (frame / Math.max(1, frames - 1)) * width}} />;
}

function BladeHeight({blade, width, height}: Pick<Props, "blade" | "width" | "height">) {
  const {height: levels} = blade;
  if (levels.length < 2) return null;
  const top = Math.max(...levels, 100);
  const bottom = Math.min(...levels, BURIED);
  const y = (level: number) => ((top - level) / (top - bottom)) * height;
  const line = levels.map((level, at) => `${((at / (levels.length - 1)) * width).toFixed(1)} ${y(level).toFixed(1)}`);
  return (
    <svg className="move-graph" width={width} height={height} viewBox={`0 0 ${width} ${height}`}>
      <rect x={0} y={y(0)} width={width} height={height - y(0)} fill={COLORS.remove} fillOpacity={0.18} />
      <path d={`M${line.join("L")}`} stroke={COLORS.water} strokeWidth={1.5} fill="none" />
    </svg>
  );
}

export default function MoveTimeline({move, blade, width, height, send}: Props) {
  const [draft, setDraft] = useState<Swing[] | null>(null);
  useEffect(() => setDraft(null), [move]);
  const swings = draft ?? move.swings;

  const drag = (at: number, change: (swing: Swing, by: number) => Swing) => (event: {clientX: number; clientY: number; stopPropagation: () => void}) => {
    event.stopPropagation();
    const before = move.swings[at];
    let latest = before;
    followPointer(
      event,
      (dx) => {
        latest = change(before, dx / width);
        setDraft(move.swings.with(at, latest));
      },
      () => {
        const {from, to} = latest;
        if (from !== before.from || to !== before.to) send({type: "editMove", move: move.name, swing: at, values: {from, to}});
      },
    );
  };

  return (
    <div
      className="waveform"
      style={{width, height}}
      onPointerDown={(event) => {
        const {left} = event.currentTarget.getBoundingClientRect();
        const start = (event.clientX - left) / width;
        send({type: "seekMove", at: within(start)});
        followPointer(event, (dx) => send({type: "seekMove", at: within(start + dx / width)}));
      }}
    >
      {swings.map((swing, at) => (
        <div
          key={at}
          className="move-hit"
          style={{left: swing.from * width, width: Math.max(2, (swing.to - swing.from) * width)}}
          onPointerDown={drag(at, ({from, to, usesBlade}, by) => {
            const start = Math.max(0, Math.min(1 - (to - from), from + by));
            return {from: start, to: start + (to - from), usesBlade};
          })}
        >
          <div className="move-edge" style={{left: -EDGE / 2, width: EDGE}} onPointerDown={drag(at, (old, by) => ({...old, from: within(Math.min(old.from + by, old.to - SHORTEST))}))} />
          <div className="move-edge" style={{right: -EDGE / 2, width: EDGE}} onPointerDown={drag(at, (old, by) => ({...old, to: within(Math.max(old.to + by, old.from + SHORTEST))}))} />
        </div>
      ))}
      <BladeHeight blade={blade} width={width} height={height} />
      <Needle frames={blade.frames} width={width} />
    </div>
  );
}
