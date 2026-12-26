import Picker from "../controls/Picker";
import Row from "../controls/Row";
import Section from "../controls/Section";
import {versionTitle} from "../courage";
import type {Exit, Send} from "../state/protocol";
import LeadsTo from "./LeadsTo";

interface Props {
  exit: Exit;
  onChange: (exit: Exit) => void;
  send: Send;
}

const SAME_HOUR = 31;
const USUAL_VERSION = 15;
const LAST_VERSION = 14;
const FADES = ["Black", "White"];

const hourTitle = (hour: number) => (hour === SAME_HOUR ? "Stays the same" : `${String(hour).padStart(2, "0")}:00`);
const fadeTitle = (fade: number) => FADES[fade] ?? `The game's fade ${fade}`;
const count = (length: number) => Array.from({length}, (_, index) => index);

export default function ExitSection({exit, onChange, send}: Props) {
  const {stage, room} = exit;
  const versionName = (version: number) =>
    version === USUAL_VERSION ? "The usual one" : `Version ${version}  ${versionTitle(stage, room, version)}`;
  return (
    <Section title="Leads to">
      <LeadsTo place={exit} onChange={(place) => onChange({...exit, ...place})} send={send} />
      <Row label="Time of day">
        <Picker
          value={hourTitle(exit.hour)}
          chosen={String(exit.hour)}
          options={[SAME_HOUR, ...count(24)].map((hour) => ({key: String(hour), title: hourTitle(hour)}))}
          onPick={(hour) => onChange({...exit, hour: Number(hour)})}
        />
      </Row>
      <Row label="Version">
        <Picker
          value={versionName(exit.layer)}
          chosen={String(exit.layer)}
          options={[USUAL_VERSION, ...count(LAST_VERSION + 1)].map((layer) => ({
            key: String(layer),
            title: versionName(layer),
          }))}
          onPick={(layer) => onChange({...exit, layer: Number(layer)})}
        />
      </Row>
      <Row label="Fade">
        <Picker
          value={fadeTitle(exit.fade)}
          chosen={String(exit.fade)}
          options={FADES.map((title, fade) => ({key: String(fade), title}))}
          onPick={(fade) => onChange({...exit, fade: Number(fade)})}
        />
      </Row>
      <div className="actions">
        <button className="action primary" onClick={() => send({type: "follow"})}>
          Go there
        </button>
      </div>
    </Section>
  );
}
