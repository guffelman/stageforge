import Icon, {COLORS, type IconName} from "../controls/Icon";
import {Tip, useTip} from "../controls/Tip";
import {HERO} from "../courage";
import type {Mode, Send, Tool} from "../state/protocol";
import {useLatest} from "../state/store";
import Rooms from "./Rooms";

const TOOLS: {tool: Tool; title: string; keys: string}[] = [
  {tool: "move", title: "Move", keys: "1"},
  {tool: "turn", title: "Turn", keys: "2"},
  {tool: "scale", title: "Scale", keys: "3"},
];
const SURFACES = [
  ["#ff4038", "Invisible wall"],
  ["#ee5cc8", "Exit"],
  ["#70b060", "Ground"],
  ["#96a0b2", "Wall"],
  ["#408cf0", "Water"],
  ["#783cbe", "Falls or sinks"],
  ["#e6d278", `${HERO} walks through`],
] as const;

interface ToolButton {
  icon: IconName;
  title: string;
  keys?: string;
  on: boolean;
  onClick: () => void;
}

export default function ViewTools({send}: {send: Send}) {
  const {mode, tool: current, canPick, canShape, solids, paths} = useLatest("state");
  const {tip, tipProps} = useTip();
  const turnMode = (next: Mode) => () => send({type: "mode", mode: mode === next ? "edit" : next});
  const button = ({icon, title, keys, on, onClick}: ToolButton) => (
    <button key={icon} {...tipProps(title, keys)} className={on ? "view-button active" : "view-button"} onClick={onClick}>
      <Icon name={icon} size={15} color={on ? COLORS.white : COLORS.text} />
    </button>
  );

  return (
    <>
      <div className="view-bar">
        <div className="view-group">
          {TOOLS.map(({tool, title, keys}) =>
            button({icon: tool, title, keys, on: mode === "edit" && tool === current, onClick: () => send({type: "tool", tool})}),
          )}
        </div>
        {(canPick || canShape) && (
          <div className="view-group">
            {canShape &&
              button({icon: "stage", title: "Shape the land", keys: "L", on: mode === "land", onClick: turnMode("land")})}
            {canShape &&
              button({
                icon: "barrier",
                title: "Paint an invisible barrier",
                keys: "K",
                on: mode === "barrier",
                onClick: turnMode("barrier"),
              })}
            {canPick &&
              button({
                icon: "piece",
                title: "Pick pieces for your own stages",
                keys: "P",
                on: mode === "pieces",
                onClick: turnMode("pieces"),
              })}
          </div>
        )}
        <Rooms send={send} />
        <div className="grow" />
        <div className="view-group">
          {button({icon: "solid", title: "Show what is solid", keys: "B", on: solids, onClick: () => send({type: "solids"})})}
          {button({icon: "path", title: "Show paths", on: paths, onClick: () => send({type: "paths"})})}
        </div>
      </div>
      {solids && (
        <div className="legend">
          {SURFACES.map(([color, meaning]) => (
            <div key={meaning} className="legend-row">
              <div className="dot" style={{background: color}} />
              <span>{meaning}</span>
            </div>
          ))}
        </div>
      )}
      <Tip tip={tip} />
    </>
  );
}
