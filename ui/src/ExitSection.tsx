import {useEffect, useMemo, useState} from "react";

import {roomTitle, stageTitle, versionTitle} from "./names";
import Picker, {type Option} from "./Picker";
import type {Arrival, Exit, ListedObject, Send} from "./protocol";
import Row from "./Row";
import Section from "./Section";
import {useLatest} from "./store";

interface Props {
  exit: Exit;
  onChange: (exit: Exit) => void;
  send: Send;
}

const SAME_HOUR = 31;
const USUAL_VERSION = 15;
const LAST_VERSION = 14;
const FADES = ["Black", "White"];

function arrivalsIn(objects: ListedObject[]): Arrival[] {
  return objects.flatMap(({room, arrival}) => (room !== null && arrival !== null ? [{room, spawn: arrival}] : []));
}

const keyOf = ({room, spawn}: Arrival) => `${room} ${spawn}`;
const hourTitle = (hour: number) => (hour === SAME_HOUR ? "Stays the same" : `${String(hour).padStart(2, "0")}:00`);
const fadeTitle = (fade: number) => FADES[fade] ?? `The game's fade ${fade}`;
const count = (length: number) => Array.from({length}, (_, index) => index);

export default function ExitSection({exit, onChange, send}: Props) {
  const {names, own} = useLatest("stages");
  const {stage: open, objects} = useLatest("scene");
  const elsewhere = useLatest("arrivals");
  const arrivalsOf = (name: string) => (name === open ? arrivalsIn(objects) : elsewhere[name]);
  const [choosing, setChoosing] = useState<string | null>(null);
  const {stage, room, spawn} = exit;
  const arrivals = arrivalsOf(stage);
  const wanted = choosing ?? stage;
  const known = arrivalsOf(wanted);
  useEffect(() => {
    if (wanted !== "" && known === undefined) send({type: "arrivals", stage: wanted});
  }, [known, wanted, send]);
  useEffect(() => {
    if (choosing === null || known === undefined) return;
    setChoosing(null);
    onChange({...exit, stage: choosing, room: known[0]?.room ?? 0, spawn: known[0]?.spawn ?? 0});
  }, [choosing, known]);

  const stages = useMemo<Option[]>(
    () => [
      ...own.map((name) => ({key: name, title: name, note: "yours"})),
      ...names.map((name) => ({key: name, title: stageTitle(name), note: name})),
    ],
    [own, names],
  );
  const pointTitle = (point: Arrival) => `${roomTitle(stage, point.room)}, point ${point.spawn}`;
  const versionName = (version: number) =>
    version === USUAL_VERSION ? "The usual one" : `Version ${version}  ${versionTitle(stage, room, version)}`;
  const missing = arrivals !== undefined && !arrivals.some((point) => keyOf(point) === keyOf(exit));

  return (
    <Section title="Leads to">
      <Row label="Stage">
        <Picker value={stageTitle(stage)} chosen={stage} options={stages} onPick={setChoosing} />
      </Row>
      <Row label="Arrives at">
        <Picker
          value={pointTitle(exit)}
          chosen={keyOf(exit)}
          options={(arrivals ?? []).map((point) => ({key: keyOf(point), title: pointTitle(point)}))}
          onPick={(key) => {
            const point = arrivals?.find((one) => keyOf(one) === key);
            if (point !== undefined) onChange({...exit, ...point});
          }}
        />
      </Row>
      {missing && <span className="problem">{`${stageTitle(stage)} has no point ${spawn} in room ${room}`}</span>}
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
