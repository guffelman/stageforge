import Icon, {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import {objectTitle} from "../courage";
import type {SceneObject, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import AssetFacts from "../world/AssetFacts";
import {lookOf} from "../world/looks";
import WhereUsed from "../world/WhereUsed";
import PutBack from "./PutBack";
import SelectionActions from "./SelectionActions";
import Transform from "./Transform";

const NOTES: Record<string, string> = {added: "Added by you", changed: "Changed by you"};

export default function PropInspector({object, send}: {object: SceneObject; send: Send}) {
  const {id, change, facts, area, model, prop, asset} = object;
  const {selectedIds} = useLatest("state");
  const isOfWorld = prop !== null && prop.region !== "";
  const {icon, color} = asset === null ? ({icon: "actor", color: COLORS.actor} as const) : lookOf(asset.kind?.icon);
  return (
    <div className="inspector">
      <Subject icon={icon} color={color} title={asset?.title ?? objectTitle(object)} note={`${NOTES[change] ?? "Part of the game"}${selectedIds.length > 1 ? ", with its far stand-in" : ""}`}>
        <SelectionActions send={send} />
      </Subject>
      <Transform object={object} isModel edit={(next) => send({type: "edit", id, ...next})} />
      {isOfWorld && prop.split && (
        <Section title="Part of a building">
          <button className="action wide" onClick={() => send({type: "pickRow", region: prop.region, object: prop.id, whole: true})}>
            <Icon name="house" size={12} />
            <span>Pick the whole building</span>
          </button>
        </Section>
      )}
      <Section title="Details">
        {change === "changed" && <PutBack ids={selectedIds} send={send} />}
        {area !== "" && <Row label="Area"><span className="line-name">{area}</span></Row>}
        {facts.map(([name, value]) => (
          <Row key={name} label={name}><span className="line-name">{value}</span></Row>
        ))}
        {asset !== null && <AssetFacts asset={asset} />}
      </Section>
      {asset !== null && <Section title="In the world"><WhereUsed key={model} model={model} send={send} /></Section>}
    </div>
  );
}
