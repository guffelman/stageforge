import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import {stageTitle} from "../courage";
import LiveScripts from "../script/LiveScripts";
import {useMissingGame} from "../project/useMissingGame";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {usePlaceWord} from "./placeWord";

export default function StagePanel({send}: {send: Send}) {
  const {stage} = useLatest("scene");
  const {scripts} = useLatest("files");
  const word = usePlaceWord();
  const missing = useMissingGame();
  if (stage === "") {
    return (
      <div className="inspector">
        <Empty icon={missing === undefined ? "stage" : "warning"} text={missing?.reason ?? `Open ${word.a} below, or make a new one`} />
      </div>
    );
  }
  const hasScript = scripts.some((script) => script.stage === stage && script.name === "stage");

  return (
    <div className="inspector">
      <Subject icon="stage" color={COLORS.stage} title={stageTitle(stage)} note={stage} />
      <Section title={`${word.One} script`}>
        <span className="quiet">Runs when the player arrives, every frame, and when they leave</span>
        <div className="actions">
          <button className={hasScript ? "action" : "action primary"} onClick={() => send({type: "stageScript"})}>
            <Icon name="script" color={hasScript ? COLORS.text : COLORS.white} />
            <span>{hasScript ? "Edit stage.luau" : `New ${word.one} script`}</span>
          </button>
        </div>
      </Section>
      <LiveScripts send={send} />
      <Empty icon="move" text={`Click something in the ${word.one} to edit it`} />
    </div>
  );
}
