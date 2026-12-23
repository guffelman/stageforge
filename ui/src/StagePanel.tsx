import Icon, {COLORS} from "./Icon";
import {stageTitle} from "./names";
import PlaySection from "./PlaySection";
import type {Play, Send} from "./protocol";
import Section from "./Section";

interface Props {
  stage: string;
  scripts: string[];
  scripted: number;
  play: Play;
  send: Send;
}

export default function StagePanel({stage, scripts, scripted, play, send}: Props) {
  if (stage === "") {
    return <span className="empty">Open a stage below, or make a new one</span>;
  }
  const hasScript = scripts.includes("stage");

  return (
    <div className="inspector">
      <div className="subject">
        <Icon name="stage" size={16} color={COLORS.stage} />
        <span className="strong">{stageTitle(stage)}</span>
      </div>
      <Section title="Stage script">
        <span className="quiet">Runs when the player arrives, every frame, and when they leave</span>
        <div className="actions">
          <button className={hasScript ? "action" : "action primary"} onClick={() => send({type: "stageScript"})}>
            <Icon name="script" color={hasScript ? COLORS.text : COLORS.white} />
            <span>{hasScript ? "Edit stage.luau" : "New stage script"}</span>
          </button>
        </div>
      </Section>
      <Section title="Mod">
        <span className="quiet">
          {`Saving writes the whole mod. ${scripted} ${scripted === 1 ? "actor has" : "actors have"} a script`}
        </span>
        <div className="actions">
          <button className="action" onClick={() => send({type: "save"})}>
            <Icon name="save" />
            <span>Save and export</span>
          </button>
          <button className="action" onClick={() => send({type: "showMod"})}>
            Show folder
          </button>
        </div>
      </Section>
      <PlaySection play={play} send={send} />
      <span className="empty">Click something in the stage to edit it</span>
    </div>
  );
}
