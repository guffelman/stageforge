import {useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import Section from "../controls/Section";
import type {DetailRow, DetailSection, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import ScriptView from "./ScriptView";
import UsesList from "./UsesList";

const FEW_ROWS = 24;
const SCRIPT_HEIGHT = 260;

interface Shared {
  opened: string | null;
  onOpen: (key: string | null) => void;
  send: Send;
}

function Detail({row, place, opened, onOpen, send}: Shared & {row: DetailRow; place: string}) {
  const {title, value, target, targetId, certain} = row;
  const isOpen = place === opened;
  const press = () => {
    if (target === "marker") {
      send({type: "goToMarker", id: targetId});
      return;
    }
    if (target === "script" && !isOpen) send({type: "openMarkerScript", id: targetId});
    onOpen(isOpen ? null : place);
  };
  return (
    <>
      <div className={target === null ? "detail" : "detail leads"} onClick={target === null ? undefined : press}>
        <span className="detail-title">{title}</span>
        <span className="detail-value">{value}</span>
        {!certain && <span className="detail-unsure">likely</span>}
        {target !== null && <Icon name={target === "marker" ? "arrival" : isOpen ? "closed" : "open"} size={10} color={COLORS.quiet} />}
      </div>
      {isOpen && target === "model" && <UsesList model={targetId} send={send} />}
      {isOpen && target === "script" && <ScriptView id={targetId} height={SCRIPT_HEIGHT} />}
    </>
  );
}

function Part({section, place, ...shared}: Shared & {section: DetailSection; place: string}) {
  const [showsAll, setShowsAll] = useState(false);
  const {title, rows, sections} = section;
  const shown = showsAll ? rows : rows.slice(0, FEW_ROWS);
  return (
    <Section title={title} count={rows.length}>
      {shown.map((row, at) => <Detail key={at} row={row} place={`${place}/${at}`} {...shared} />)}
      {shown.length < rows.length && (
        <button className="action" onClick={() => setShowsAll(true)}>
          <span>{`Show all ${rows.length}`}</span>
        </button>
      )}
      {sections.map((inner) => <Part key={inner.id} section={inner} place={`${place}/${inner.id}`} {...shared} />)}
    </Section>
  );
}

export default function MarkerDetails({send}: {send: Send}) {
  const {details} = useLatest("markerDetails");
  const [opened, setOpened] = useState<string | null>(null);
  if (details === null || details.reading) return <span className="note">Reading what is known about it</span>;
  if (details.problem !== "") return <span className="note problem">{details.problem}</span>;
  return (
    <>
      {details.sections.map((section) => (
        <Part key={section.id} section={section} place={section.id} opened={opened} onOpen={setOpened} send={send} />
      ))}
    </>
  );
}
