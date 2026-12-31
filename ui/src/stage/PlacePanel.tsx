import Empty from "../controls/Empty";
import {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import type {Place} from "../state/protocol";
import {useLatest} from "../state/store";

export function useOpenPlace(): Place | undefined {
  const {stage} = useLatest("scene");
  const {places} = useLatest("stages");
  return places.find((place) => place.stage === stage);
}

export default function PlacePanel({place}: {place: Place}) {
  const {objects, removed} = useLatest("scene");
  const {props} = useLatest("props");
  const missing = props.filter(({readable}) => !readable).length;
  return (
    <div className="inspector">
      <Subject icon="stage" color={COLORS.stage} title={place.title} note={`${place.objects.toLocaleString()} objects`} />
      <Section title="What is in it">
        <Row label="Added by you"><span>{objects.filter(({change}) => change === "added").length}</span></Row>
        <Row label="Changed by you"><span>{objects.filter(({change}) => change === "changed").length}</span></Row>
        <Row label="Removed by you"><span>{removed.length}</span></Row>
        <Row label="Different props"><span>{props.length}</span></Row>
        {missing > 0 && <Row label="Without a model"><span>{missing}</span></Row>}
      </Section>
      {missing > 0 && <span className="note">Some models are in game files that are not in your game folder. Turn on the box above the view to see where they stand</span>}
      <Empty icon="move" text="Click a building to move, turn, scale, copy or remove it" />
    </div>
  );
}
