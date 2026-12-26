import ActionRows from "./ActionRows";
import {COLORS} from "./Icon";
import ListPicker from "./ListPicker";
import {enemyOptions, type GoalValue, GOALS, newMissionStep} from "./missions";
import {STORY_OPTIONS} from "./modActions";
import type {MissionGoal, MissionStep} from "./protocol";
import Row from "./Row";
import StepCard, {AddStep, type StepLook, swapped} from "./StepCard";
import {useLatest} from "./store";
import TalkValue from "./TalkValue";
import TextField from "./TextField";
import {useStages} from "./useStages";
import ValueField from "./ValueField";

const LOOKS: Record<MissionGoal, StepLook> = {
  told: {title: "Until a talk or script says so", add: "Talk or script", icon: "talk", color: COLORS.stage},
  item: {title: "Until Link has an item", add: "Have an item", icon: "item", color: COLORS.chest},
  rupees: {title: "Until Link has the rupees", add: "Have rupees", icon: "add", color: COLORS.arrival},
  beat: {title: "Until enemies are beaten", add: "Beat enemies", icon: "enemy", color: COLORS.remove},
  stage: {title: "Until Link gets somewhere", add: "Reach a stage", icon: "stage", color: COLORS.water},
  switch: {title: "Until a switch is on", add: "Switch on", icon: "switch", color: COLORS.actor},
  story: {title: "Until a story flag is on", add: "Story flag on", icon: "story", color: COLORS.area},
};
const MOST_ENEMIES = 255;

interface StepProps {
  step: MissionStep;
  onChange: (part: Partial<MissionStep>) => void;
}

function EnemyRows({step: {value, count}, onChange}: StepProps) {
  const {actors} = useLatest("actors");
  return (
    <>
      <Row label="Enemy">
        <ListPicker options={enemyOptions(actors)} value={String(value)} empty={String(value)} onPick={(next) => onChange({value: next})} />
      </Row>
      <Row label="How many">
        <ValueField
          value={count}
          onChange={(next) => onChange({count: Math.min(MOST_ENEMIES, Math.max(1, Math.round(Number(next))))})}
        />
      </Row>
    </>
  );
}

function Wanted({kind, step, onChange}: StepProps & {kind?: GoalValue}) {
  const {stage: open} = useLatest("scene");
  const stages = useStages();
  const {value, stage} = step;
  const stagePicker = (picked: string, onPick: (key: string) => void) => (
    <Row label="Stage">
      <ListPicker options={stages} value={picked} empty="Pick a stage" onPick={onPick} />
    </Row>
  );
  switch (kind) {
    case undefined:
      return null;
    case "enemy":
      return <EnemyRows step={step} onChange={onChange} />;
    case "stage":
      return stagePicker(String(value), (next) => onChange({value: next}));
    case "story":
      return (
        <Row label="Flag">
          <ListPicker options={STORY_OPTIONS} value={String(value)} empty={`Number ${value}`} onPick={(key) => onChange({value: Number(key)})} />
        </Row>
      );
    case "switch":
      return (
        <>
          {stagePicker(stage, (next) => onChange({stage: next}))}
          <Row label="Switch">
            <TalkValue kind={stage === open ? "switch" : "number"} value={Number(value)} onChange={(next) => onChange({value: next})} />
          </Row>
        </>
      );
    default:
      return (
        <Row label={kind === "item" ? "Item" : "Rupees"}>
          <TalkValue kind={kind} value={Number(value)} onChange={(next) => onChange({value: next})} />
        </Row>
      );
  }
}

interface Props {
  steps: MissionStep[];
  onChange: (steps: MissionStep[]) => void;
}

export default function MissionSteps({steps, onChange}: Props) {
  const {stage} = useLatest("scene");
  const add = (name: MissionGoal) => {
    const goal = GOALS.find((one) => one.name === name);
    if (goal !== undefined) onChange([...steps, newMissionStep(goal, stage)]);
  };
  return (
    <>
      {steps.map((step, at) => {
        const change = (part: Partial<MissionStep>) => onChange(steps.with(at, {...step, ...part}));
        const look = LOOKS[step.goal];
        return (
          <StepCard
            key={at}
            look={{...look, title: `${at + 1}. ${look.title}`}}
            at={at}
            count={steps.length}
            onMove={(to) => onChange(swapped(steps, at, to))}
            onRemove={() => steps.length > 1 && onChange(steps.toSpliced(at, 1))}
          >
            <Row label="Tells the player">
              <TextField value={step.text} onCommit={(text) => change({text: text.trim()})} />
            </Row>
            <Wanted kind={GOALS.find(({name}) => name === step.goal)?.value} step={step} onChange={change} />
            <ActionRows label="Then" nothing="Nothing more" {...step.reward} onChange={(reward) => change({reward})} />
          </StepCard>
        );
      })}
      <AddStep looks={LOOKS} onAdd={add} />
    </>
  );
}
