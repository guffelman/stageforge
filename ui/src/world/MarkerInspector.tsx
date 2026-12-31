import Icon, {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import type {OpenMarker, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import MarkerDetails from "./MarkerDetails";
import MarkerIcon from "./MarkerIcon";

export default function MarkerInspector({marker, send}: {marker: OpenMarker; send: Send}) {
  const {kinds} = useLatest("markers");
  const {marker: number, title, id, place} = marker;
  const kind = kinds[marker.kind];
  return (
    <div className="inspector">
      <div className="subject">
        {kind !== undefined && <MarkerIcon kind={kind} row={marker} size={34} />}
        <div className="subject-about">
          <span className="subject-title">{title}</span>
          <span className="code">{kind?.title ?? ""}</span>
        </div>
        <button className="tool-button" onClick={() => send({type: "dropMarker"})}>
          <Icon name="close" size={10} color={COLORS.quiet} />
        </button>
      </div>
      <Section title="Details">
        <Row label="Place"><span>{place}</span></Row>
        <Row label="Name in the game"><span className="path">{id}</span></Row>
        <button className="action" onClick={() => send({type: "selectMarker", marker: number, go: true})}>
          <Icon name="arrival" size={12} />
          <span>Go there</span>
        </button>
      </Section>
      <MarkerDetails key={number} send={send} />
    </div>
  );
}
