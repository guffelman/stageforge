import {useEffect, useState} from "react";

import Dialog from "../controls/Dialog";
import {COLORS} from "../controls/Icon";
import IconTile from "../controls/IconTile";
import OnOff from "../controls/OnOff";
import type {Module, RecentProject, Send, Start} from "../state/protocol";
import {useLatest} from "../state/store";
import {CHOOSE_DISC, discText, PICK_DISC, WHY_DISC} from "./DiscNotice";
import ModuleCard, {keyOf} from "./ModuleCard";

interface StepProps {
  start: Start;
  modules: Module[];
  chosen: Module | undefined;
  onClose?: () => void;
  send: Send;
}

const canPick = ({state}: Module) => state === "ready" || state === "missing";

const titleOf = (modules: Module[], id: string) => modules.find((module) => module.id === id)?.title ?? id;

const ANOTHER = "Choose another project";

function question({asks}: Start) {
  if (asks === null) return {title: "Which game do you want to make a mod for?", note: "Each one comes with its own stages, actors and sounds"};
  return {title: `Which game is ${asks.name} for?`, note: "The project does not say it. Your choice is kept in the project"};
}

interface ListProps {
  modules: Module[];
  chosen?: Module;
  onPick?: (module: Module) => void;
  send: Send;
}

function Cards({modules, chosen, onPick, send}: ListProps) {
  return (
    <div className="modules">
      {modules.map((module) => (
        <ModuleCard
          key={keyOf(module)}
          module={module}
          chosen={module === chosen}
          onPick={onPick !== undefined && canPick(module) ? () => onPick(module) : undefined}
          onAllow={() => send({type: "allowPlugin", plugin: module.plugin})}
        />
      ))}
    </div>
  );
}

function MissingStep({name, module, modules, onClose, onOther, send}: {name: string; module: string; modules: Module[]; onClose?: () => void; onOther: () => void; send: Send}) {
  const waiting = modules.filter((one) => !canPick(one));
  return (
    <Dialog
      icon="warning"
      color={COLORS.chest}
      title={`${name} is for a game that is not loaded`}
      note={`The project was made for "${module}"`}
      actions={[{title: ANOTHER, onPick: onOther}, {title: "Show the plugins folder", onPick: () => send({type: "showModules"})}]}
      onClose={onClose}
      wide
    >
      <div className="module-help">
        {waiting.length > 0 && <span>One of these may be the missing game. They are installed, but not loaded.</span>}
        {waiting.length === 0 && <span>Put the plugin of the game into the plugins folder and start Stageforge again. The project stays as it is until then.</span>}
      </div>
      {waiting.length > 0 && <Cards modules={waiting} send={send} />}
    </Dialog>
  );
}

function ModuleStep({start, modules, chosen, onClose, onPick, onOther, send}: StepProps & {onPick: (module: Module) => void; onOther: () => void}) {
  const {asks} = start;
  const next = chosen !== undefined ? [{title: "Continue", onPick: () => onPick(chosen)}] : [];
  const other = asks !== null ? [{title: ANOTHER, onPick: onOther}] : [];
  const again = modules.some(({state}) => state === "missing") ? [{title: "Try again", onPick: () => send({type: "lookAgain"})}] : [];
  return (
    <Dialog icon="layers" color={COLORS.door} {...question(start)} actions={[...next, ...again, ...other]} onClose={onClose} wide>
      <Cards modules={modules} chosen={chosen} onPick={onPick} send={send} />
      {modules.length === 0 && <span className="module-help">No game is installed</span>}
    </Dialog>
  );
}

function DiscStep({game, onClose, onBack, onLater, send}: {game: string; onClose?: () => void; onBack: () => void; onLater: () => void; send: Send}) {
  const disc = useLatest("disc");
  const {problem, reading} = disc;
  return (
    <Dialog
      icon="disc"
      color={COLORS.chest}
      title={CHOOSE_DISC}
      note={WHY_DISC}
      actions={[
        {title: PICK_DISC, disabled: reading, onPick: () => send({type: "chooseDisc"})},
        {title: "Not now", disabled: reading, onPick: onLater},
      ]}
      onClose={onClose}
      wide
    >
      <div className="module-bar">
        <button className="action" disabled={reading} onClick={onBack}>Change game</button>
        <span className="strong line-name">{game}</span>
      </div>
      <div className="module-help">
        {!reading && problem !== "" && <span className="module-reason">{discText(disc)}</span>}
        {!reading && problem === "" && <span className="quiet">Choose the .iso or .rvz file of your own disc. Stageforge remembers it and never changes it</span>}
        {reading && <span className="quiet">{discText(disc)}</span>}
      </div>
    </Dialog>
  );
}

function ProjectRow({project, tag, onOpen}: {project: RecentProject; tag: string; onOpen: () => void}) {
  const {name, path, there, problem} = project;
  const opens = there && problem === "";
  return (
    <div className={opens ? "recent-item" : "recent-item gone"} onClick={() => opens && onOpen()}>
      <IconTile icon="folder" color={opens ? COLORS.chest : COLORS.faint} />
      <div className="subject-about">
        <span className="strong line-name">{name}</span>
        <span className="quiet line-name">{problem === "" ? path : problem}</span>
      </div>
      {opens && tag !== "" && <span className="module-tag">{tag}</span>}
      {!there && <span className="missing">Not there any more</span>}
      {problem !== "" && <span className="missing">Cannot be read</span>}
    </div>
  );
}

function ProjectStep({start, modules, chosen, onClose, onBack, send}: StepProps & {onBack: () => void}) {
  const [all, setAll] = useState(false);
  const {projects} = start;
  const id = chosen?.id;
  const own = projects.filter(({module}) => module === id || module === "");
  const shown = all ? projects : own;
  const others = projects.length - own.length;
  const tagOf = ({module}: RecentProject) => {
    if (module === "") return "No game yet";
    return all ? titleOf(modules, module) : "";
  };
  const open = ({path, module}: RecentProject) => {
    if (module !== "") return send({type: "openProject", path});
    return send({type: "openProject", path, module: id});
  };
  return (
    <Dialog
      icon="project"
      color={COLORS.chest}
      title="Which project do you want to work on?"
      note={shown.length === 0 ? "Projects you open or save show up here" : "Pick one, or start a new one"}
      actions={[
        {title: "New project", onPick: () => send({type: "newProject", module: id})},
        {title: "Open project", onPick: () => send({type: "chooseProject", module: id})},
      ]}
      onClose={onClose}
      wide
    >
      <div className="module-bar">
        <button className="action" onClick={onBack}>Change game</button>
        <span className="strong line-name">{chosen?.title}</span>
        <div className="filler" />
        {others > 0 && <span className="quiet">{`All games, ${others} more`}</span>}
        {others > 0 && <OnOff on={all} onChange={setAll} />}
      </div>
      {shown.length > 0 && (
        <div className="recent">
          {shown.map((project) => <ProjectRow key={project.path} project={project} tag={tagOf(project)} onOpen={() => open(project)} />)}
        </div>
      )}
    </Dialog>
  );
}

function Steps({start: told, send}: {start: Start; send: Send}) {
  const [left, setLeft] = useState<Start | null>(null);
  const start = left === told ? {...told, asks: null} : told;
  const {last, asks, first} = start;
  const modules = useLatest("modules");
  const [step, setStep] = useState(told.step);
  const [picked, setPicked] = useState(last);
  const [later, setLater] = useState(false);
  const {there} = useLatest("disc");
  useEffect(() => setStep(told.step), [told]);
  const usable = modules.filter(canPick);
  const chosen = usable.find(({id}) => id === picked) ?? (usable.length === 1 ? usable[0] : undefined);
  const onClose = first ? undefined : () => send({type: "closeStart"});
  const pick = ({id}: Module) => {
    if (asks !== null) return send({type: "openProject", path: asks.path, module: id});
    setPicked(id);
    setStep("projects");
  };
  const other = () => {
    setLeft(told);
    setStep("projects");
  };
  if (asks !== null && asks.module !== "") {
    return <MissingStep name={asks.name} module={asks.module} modules={modules} onClose={onClose} onOther={other} send={send} />;
  }
  if (step === "modules" || chosen === undefined) {
    return <ModuleStep start={start} modules={modules} chosen={asks === null ? chosen : undefined} onClose={onClose} onPick={pick} onOther={other} send={send} />;
  }
  if (first && asks === null && chosen.disc && !there && !later) {
    return <DiscStep game={chosen.title} onClose={onClose} onBack={() => setStep("modules")} onLater={() => setLater(true)} send={send} />;
  }
  return <ProjectStep start={start} modules={modules} chosen={chosen} onClose={onClose} onBack={() => setStep("modules")} send={send} />;
}

export default function StartScreen({send}: {send: Send}) {
  const start = useLatest("start");
  return start === null ? null : <Steps start={start} send={send} />;
}
