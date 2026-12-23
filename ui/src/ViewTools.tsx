import Icon, {COLORS, type IconName} from "./Icon";
import type {EditorState, Send, Tool} from "./protocol";
import {Tip, useTip} from "./Tip";

const TOOLS: [Tool, string][] = [
  ["move", "Move (1)"],
  ["turn", "Turn (2)"],
  ["scale", "Scale (3)"],
];
const SURFACES = [
  ["#ff4038", "Invisible wall"],
  ["#ee5cc8", "Exit"],
  ["#70b060", "Ground"],
  ["#96a0b2", "Wall"],
  ["#408cf0", "Water"],
  ["#783cbe", "Falls or sinks"],
  ["#e6d278", "Link walks through"],
] as const;

export default function ViewTools({state, send}: {state: EditorState; send: Send}) {
  const {tip, tipProps} = useTip();
  const button = (name: IconName, text: string, on: boolean, click: () => void) => (
    <button key={name} {...tipProps(text)} className={on ? "strip-button active" : "strip-button"} onClick={click}>
      <Icon name={name} size={18} color={COLORS.white} />
    </button>
  );

  return (
    <>
      <div className="strip">
        {TOOLS.map(([tool, text]) => button(tool, text, tool === state.tool, () => send({type: "tool", tool})))}
        <div className="gap" />
        {button("magnet", "Snap to steps", state.snapping, () => send({type: "snap", on: !state.snapping}))}
        {button("drop", "Drop to the ground (G)", false, () => send({type: "ground"}))}
        <div className="gap" />
        {button("solid", "Show what is solid (B)", state.solids, () => send({type: "solids", on: !state.solids}))}
      </div>
      {state.solids && (
        <div className="legend">
          {SURFACES.map(([color, meaning]) => (
            <div key={meaning} className="hint">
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
