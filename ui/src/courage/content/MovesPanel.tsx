import {useEffect, useState} from "react";

import CreatureSounds from "./CreatureSounds";
import Empty from "../../controls/Empty";
import Icon, {COLORS} from "../../controls/Icon";
import MoveTimeline from "./MoveTimeline";
import type {PanelProps} from "../../controls/panel";
import type {Blade, CreatureMove, CreatureMoves, Send, Swing} from "../../state/protocol";
import {useLatest} from "../../state/store";
import TextField from "../../controls/TextField";

export const MOVES_TAB = "moves";

const HEAD = 36;
const LIST = 200;
const PADDING = 10;
const GRAPH_SHARE = 0.45;
const FRAMES_PER_SECOND = 30;

const TITLES: Record<string, string> = {
  power: "Damage",
  reach: "Reach",
  stands: "Swings from",
  width: "Width of the hit",
  near: "Used from",
  far: "Used up to",
  closes: "Steps closer",
  lunge: "Lunges",
  retreats: "Steps back",
  leaps: "Leaps at",
  pounds: "Shakes the ground",
  stirs: "Stirs the air",
  enters: "Blends in until",
  leaves: "Can go on from",
};

const neat = (value: number) => String(Math.round(value * 1000) / 1000);

function Amount({title, value, onChange}: {title: string; value: number; onChange: (value: number) => void}) {
  return (
    <label className="move-number">
      <span className="quiet">{title}</span>
      <TextField
        value={neat(value)}
        onCommit={(text) => {
          const typed = Number(text);
          if (text.trim() !== "" && Number.isFinite(typed)) onChange(typed);
        }}
      />
    </label>
  );
}

function warningOf({swings, stands, hasClip}: CreatureMove, {height, reach}: Blade, bodyReach: number) {
  if (!hasClip) return "The model has no animation with this name";
  const last = height.length - 1;
  const hits = swings.filter(({usesBlade}) => usesBlade);
  if (last < 1 || hits.length === 0) return "";
  const during = (levels: number[]) => hits.flatMap(({from, to}: Swing) => levels.slice(Math.floor(from * last), Math.ceil(to * last) + 1));
  const lowest = Math.round(Math.min(...during(height)));
  const farthest = Math.round(Math.max(...during(reach)));
  const depth = lowest < 0 ? `goes ${-lowest} into the floor` : `stays ${lowest} above the floor`;
  return `While it hits, the blade ${depth} and gets ${farthest} away. It swings from ${Math.round(stands * bodyReach)}`;
}

function Editor({move, width, height, send}: PanelProps & {move: CreatureMove}) {
  const shown = useLatest("blade");
  const {reach} = useLatest("moves");
  const {frame, playing} = useLatest("moveFrame");
  const blade = shown.move === move.name ? shown : {move: move.name, frames: 0, reach: [], height: []};
  const edit = (name: string, value: number, swing: number | null = null) => send({type: "editMove", move: move.name, swing, values: {[name]: value}});
  const graph = Math.max(48, Math.round((height - HEAD) * GRAPH_SHARE));
  return (
    <div className="column">
      <div className="script-head" style={{height: HEAD}}>
        <span className="strong">{move.name}</span>
        <button className="action primary" onClick={() => send({type: "playMove", on: !playing})}>
          <Icon name={playing ? "stop" : "play"} size={11} color={COLORS.white} />
          <span>{playing ? "Stop" : "Play"}</span>
        </button>
        <span className="quiet">{`${(frame / FRAMES_PER_SECOND).toFixed(2)} of ${(blade.frames / FRAMES_PER_SECOND).toFixed(2)} s`}</span>
        <span className="quiet line-name">{warningOf(move, blade, reach)}</span>
      </div>
      <div className="sound-body">
        <MoveTimeline move={move} blade={blade} width={width - 2 * PADDING} height={graph} send={send} />
      </div>
      <div className="move-numbers" style={{height: height - HEAD - graph - PADDING}}>
        {move.swings.map(({from, to}, at) => (
          <div key={at} className="move-swing">
            <Amount title={`Hit ${at + 1} from`} value={from} onChange={(value) => edit("from", value, at)} />
            <Amount title="to" value={to} onChange={(value) => edit("to", value, at)} />
          </div>
        ))}
        {Object.entries({stands: move.stands, ...move.numbers}).map(([name, value]) => (
          <Amount key={name} title={TITLES[name] ?? name} value={value} onChange={(next) => edit(name, next)} />
        ))}
      </div>
    </div>
  );
}

function useMovesOf(id: number | null, {object, moves}: CreatureMoves, chosen: string, send: Send) {
  useEffect(() => {
    if (id !== null) send({type: "openMoves", id});
  }, [id, send]);
  useEffect(() => () => send({type: "closeMoves"}), [send]);
  const first = moves[0]?.name;
  const isMissing = object !== null && !moves.some(({name}) => name === chosen);
  useEffect(() => {
    if (isMissing && first !== undefined) send({type: "chooseMove", move: first});
  }, [isMissing, first, send]);
}

export default function MovesPanel({width, height, send}: PanelProps) {
  const {selected} = useLatest("state");
  const table = useLatest("moves");
  const {move: chosen} = useLatest("blade");
  const [showsSounds, setShowsSounds] = useState(false);
  const {object, loading, problem, moves} = table;
  const isCreature = selected?.use === "creature";
  useMovesOf(isCreature ? selected.id : null, table, chosen, send);
  const move = moves.find(({name}) => name === chosen) ?? moves[0];
  if (object === null) return <Empty icon="path" text="Select a creature that fights to see its moves" height={height} />;
  if (problem !== "") return <Empty icon="warning" text={problem} height={height} />;
  if (move === undefined && table.sounds.length === 0) return <Empty icon="path" text="The script of this creature has no moves and no sounds" height={height} />;
  const editor = () => {
    if (loading) return <Empty icon="time" text="Reading the model" height={height} />;
    if (showsSounds || move === undefined) return <CreatureSounds key={object} width={width - LIST} height={height} send={send} />;
    return <Editor move={move} width={width - LIST} height={height} send={send} />;
  };
  const choose = (name: string) => {
    setShowsSounds(false);
    send({type: "chooseMove", move: name});
  };
  return (
    <div className="settings" style={{height}}>
      <div className="settings-pages">
        <div className={showsSounds ? "page on" : "page"} onClick={() => setShowsSounds(true)}>
          <Icon name="sound" size={13} color={COLORS.area} />
          <span className="line-name">Sounds</span>
        </div>
        {moves.map(({name, hasClip}) => (
          <div key={name} className={!showsSounds && name === move?.name ? "page on" : "page"} onClick={() => choose(name)}>
            <Icon name={hasClip ? "path" : "warning"} size={13} color={hasClip ? COLORS.actor : COLORS.remove} />
            <span className="line-name">{name}</span>
          </div>
        ))}
      </div>
      {editor()}
    </div>
  );
}
