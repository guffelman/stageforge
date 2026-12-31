import {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import {useLatest} from "../state/store";
import {countOf} from "./looks";

const MEGABYTE = 1 << 20;

export default function WorldPanel({title}: {title: string}) {
  const {objects, regions, spots, models, layers, added, changed, removed} = useLatest("world");
  const progress = useLatest("progress");
  const parts: [string, number][] = [
    ["Parts", regions],
    ["Models", models],
    ["Spots", spots],
    ["Layers", layers],
  ];
  const changes: [string, number][] = [
    ["Added", added],
    ["Changed", changed],
    ["Removed", removed],
  ];
  const numbers = (rows: [string, number][]) =>
    rows.map(([name, count]) => <Row key={name} label={name}><span>{count.toLocaleString()}</span></Row>);
  const bytes = progress.regionBytes + progress.modelBytes;
  return (
    <div className="inspector">
      <Subject icon="stage" color={COLORS.stage} title={title} note={countOf(objects, "object")} />
      <Section title="Your changes">{numbers(changes)}</Section>
      <Section title="What is in it">{numbers(parts.filter(([, count]) => count > 0))}</Section>
      <Section title="Loaded around you">
        <Row label="Parts"><span>{`${progress.regions.toLocaleString()} of ${progress.wanted.toLocaleString()} wanted here`}</span></Row>
        <Row label="Models"><span>{progress.models.toLocaleString()}</span></Row>
        <Row label="Memory"><span>{`${Math.round(bytes / MEGABYTE).toLocaleString()} MB`}</span></Row>
      </Section>
      {progress.full && <span className="note problem">The memory for the world is full. Turn down Distance above the view to see everything near you</span>}
      <span className="note">Click a building in the view to move, turn, scale, copy or remove it. Click the map to go somewhere else</span>
    </div>
  );
}
