import {useEffect, useState} from "react";

import Picker from "../controls/Picker";
import Row from "../controls/Row";
import {roomTitle, stageTitle, useStages} from "../courage";
import type {Arrival, Destination, ListedObject, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {usePlaceWord} from "../stage/placeWord";

interface Props {
  place: Destination;
  onChange: (place: Destination) => void;
  send: Send;
}

function arrivalsIn(objects: ListedObject[]): Arrival[] {
  return objects.flatMap(({room, arrival}) => (room !== null && arrival !== null ? [{room, spawn: arrival}] : []));
}

const keyOf = ({room, spawn}: Arrival) => `${room} ${spawn}`;

export default function LeadsTo({place, onChange, send}: Props) {
  const {stage: open, objects} = useLatest("scene");
  const elsewhere = useLatest("arrivals");
  const arrivalsOf = (name: string) => (name === open ? arrivalsIn(objects) : elsewhere[name]);
  const [choosing, setChoosing] = useState<string | null>(null);
  const {stage, room, spawn} = place;
  const arrivals = arrivalsOf(stage);
  const wanted = choosing ?? stage;
  const known = arrivalsOf(wanted);
  useEffect(() => {
    if (wanted !== "" && known === undefined) send({type: "arrivals", stage: wanted});
  }, [known, wanted, send]);
  useEffect(() => {
    if (choosing === null || known === undefined) return;
    setChoosing(null);
    onChange({stage: choosing, room: known[0]?.room ?? 0, spawn: known[0]?.spawn ?? 0});
  }, [choosing, known]);

  const stages = useStages();
  const {One} = usePlaceWord();
  const pointTitle = (point: Arrival) => `${roomTitle(stage, point.room)}, point ${point.spawn}`;
  const missing = arrivals !== undefined && !arrivals.some((point) => keyOf(point) === keyOf(place));

  return (
    <>
      <Row label={One}>
        <Picker value={stageTitle(stage)} chosen={stage} options={stages} onPick={setChoosing} />
      </Row>
      <Row label="Arrives at">
        <Picker
          value={pointTitle(place)}
          chosen={keyOf(place)}
          options={(arrivals ?? []).map((point) => ({key: keyOf(point), title: pointTitle(point)}))}
          onPick={(key) => {
            const point = arrivals?.find((one) => keyOf(one) === key);
            if (point !== undefined) onChange({stage, ...point});
          }}
        />
      </Row>
      {missing && <span className="problem">{`${stageTitle(stage)} has no point ${spawn} in room ${room}`}</span>}
    </>
  );
}
