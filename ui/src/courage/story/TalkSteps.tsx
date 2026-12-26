import Icon, {COLORS} from "../../controls/Icon";
import Picker from "../../controls/Picker";
import StepCard, {AddStep, type StepLook, swapped} from "../../controls/StepCard";
import TextField from "../../controls/TextField";
import type {TalkAnswer, TalkKind, TalkStep} from "../../state/protocol";
import {useLatest} from "../../state/store";
import {MissionAt} from "./MissionPicker";
import {ACTIONS, CHECKS, newStep} from "./talks";
import TalkText from "./TalkText";
import TalkValue from "./TalkValue";

const KINDS: Record<TalkKind, StepLook> = {
  say: {title: "Say", add: "Say something", icon: "talk", color: COLORS.stage},
  ask: {title: "Ask", add: "Ask a question", icon: "ask", color: COLORS.actor},
  check: {title: "If", add: "Check something", icon: "filter", color: COLORS.area},
  do: {title: "Do", add: "Make something happen", icon: "item", color: COLORS.chest},
  go: {title: "Go on with", add: "Go on with another", icon: "exit", color: COLORS.exit},
};
const BRANCHES = ["If so", "If not"];
const MOST_ANSWERS = 3;
const FEWEST_ANSWERS = 2;

interface StepProps {
  step: TalkStep;
  onChange: (step: TalkStep) => void;
}

function RuleStep({step, onChange}: StepProps) {
  const {missions} = useLatest("missions");
  const {name: chosen, value = 0, count = 0} = step;
  const rules = (step.kind === "check" ? CHECKS : ACTIONS).filter((one) => one.value !== "mission" || missions.length > 0 || one.name === chosen);
  const rule = rules.find(({name}) => name === chosen);
  const pick = (name: string) => {
    const isMission = rules.some((one) => one.name === name && one.value === "mission");
    onChange({...step, name, value: isMission ? missions[0]?.number : 0, count: isMission ? 1 : 0});
  };
  return (
    <div className="talk-rule">
      <Picker
        value={rule?.title ?? ""}
        chosen={chosen}
        options={rules.map(({name, title}) => ({key: name, title}))}
        onPick={pick}
      />
      {rule?.value === "mission" && (
        <MissionAt value={value} step={count} onChange={(next, at) => onChange({...step, value: next, count: at})} />
      )}
      {rule?.value !== undefined && rule.value !== "mission" && (
        <TalkValue kind={rule.value} value={value} onChange={(next) => onChange({...step, value: next})} />
      )}
    </div>
  );
}

function GoStep({step, onChange}: StepProps) {
  const {talks} = useLatest("talks");
  return (
    <Picker
      value={step.name ?? ""}
      chosen={step.name}
      options={talks.map(({name}) => ({key: name, title: name}))}
      onPick={(name) => onChange({...step, name})}
    />
  );
}

function Content({step, onChange}: StepProps) {
  switch (step.kind) {
    case "say":
    case "ask":
      return <TalkText text={step.text ?? ""} onCommit={(text) => onChange({...step, text})} />;
    case "check":
    case "do":
      return <RuleStep step={step} onChange={onChange} />;
    case "go":
      return <GoStep step={step} onChange={onChange} />;
  }
}

function Answers({step, talk, onChange}: StepProps & {talk: string}) {
  const answers = step.answers ?? [];
  const isAsk = step.kind === "ask";
  const change = (at: number, answer: TalkAnswer) => onChange({...step, answers: answers.with(at, answer)});
  return (
    <>
      {answers.map((answer, at) => (
        <div key={at} className="talk-answer">
          <div className="talk-answer-head">
            {isAsk ? (
              <TextField value={answer.text ?? ""} onCommit={(text) => change(at, {...answer, text})} />
            ) : (
              <span className="quiet">{BRANCHES[at]}</span>
            )}
            {isAsk && answers.length > FEWEST_ANSWERS && (
              <button className="tool-button" onClick={() => onChange({...step, answers: answers.toSpliced(at, 1)})}>
                <Icon name="close" size={10} />
              </button>
            )}
          </div>
          <TalkSteps steps={answer.steps} talk={talk} onChange={(steps) => change(at, {...answer, steps})} />
        </div>
      ))}
      {isAsk && answers.length < MOST_ANSWERS && (
        <button className="link" onClick={() => onChange({...step, answers: [...answers, {text: "Maybe", steps: []}]})}>
          Add a third answer
        </button>
      )}
    </>
  );
}

interface Props {
  steps: TalkStep[];
  talk: string;
  onChange: (steps: TalkStep[]) => void;
}

export default function TalkSteps({steps, talk, onChange}: Props) {
  const ended = steps[steps.length - 1]?.kind === "go";
  return (
    <div className="steps">
      {steps.map((step, at) => {
        const change = (next: TalkStep) => onChange(steps.with(at, next));
        return (
          <StepCard
            key={at}
            look={KINDS[step.kind]}
            at={at}
            count={steps.length}
            onMove={(to) => onChange(swapped(steps, at, to))}
            onRemove={() => onChange(steps.toSpliced(at, 1))}
          >
            <Content step={step} onChange={change} />
            <Answers step={step} talk={talk} onChange={change} />
          </StepCard>
        );
      })}
      {!ended && <AddStep looks={KINDS} onAdd={(kind) => onChange([...steps, newStep(kind, talk)])} />}
    </div>
  );
}
