import Icon, {COLORS} from "./Icon";
import {stageTitle} from "./names";
import PlayButton from "./PlayButton";
import type {EditorState, Play, Send} from "./protocol";
import TimeSlider from "./TimeSlider";
import Versions from "./Versions";

interface Props {
  stage: string;
  isOwn: boolean;
  state: EditorState;
  layers: number[];
  play: Play;
  width: number;
  send: Send;
}

export default function Toolbar({stage, isOwn, state, layers, play, width, send}: Props) {
  const {unsaved, canUndo, canRedo, layer, hour} = state;
  return (
    <div className="toolbar">
      <Icon name="stage" size={16} color={COLORS.stage} />
      <span className="stage-name">{stage === "" ? "No stage open" : stageTitle(stage)}</span>
      {stageTitle(stage) !== stage && <span className="code">{`(${stage})`}</span>}
      <div className="divider" />
      <button className="tool-text" onClick={() => send({type: "create"})}>
        <Icon name="stage" />
        <span>New stage</span>
      </button>
      <button className="tool-text" disabled={!isOwn} onClick={() => send({type: "import"})}>
        <Icon name="actor" />
        <span>Add model</span>
      </button>
      <div className="divider" />
      <button className={unsaved ? "tool-text primary" : "tool-text"} onClick={() => send({type: "save"})}>
        <Icon name="save" color={unsaved ? COLORS.white : COLORS.text} />
        <span>{unsaved ? "Save changes" : "Saved"}</span>
      </button>
      <PlayButton play={play} disabled={stage === ""} send={send} />
      <div className="divider" />
      <button className="tool-button" disabled={!canUndo} onClick={() => send({type: "undo"})}>
        <Icon name="undo" />
      </button>
      <button className="tool-button" disabled={!canRedo} onClick={() => send({type: "redo"})}>
        <Icon name="redo" />
      </button>
      <Versions layers={layers} shown={layer} send={send} />
      <TimeSlider hour={hour} right={width - 10} onChange={(next) => send({type: "hour", hour: next})} />
    </div>
  );
}
