import type {ReactNode} from "react";

import Icon, {COLORS, type IconName} from "../controls/Icon";
import IconTile from "../controls/IconTile";
import type {PanelProps} from "../controls/panel";
import {stageTitle} from "../courage";
import {usePlaceWord} from "../stage/placeWord";
import {useStageGroups} from "../stage/StagePicker";
import {openPanel, openWorkspace, turnDrawer} from "../state/layouts";
import {problemCount} from "../state/log";
import type {Module, Send} from "../state/protocol";
import {showStages, useGoTo, useLatest} from "../state/store";
import DiscNotice from "./DiscNotice";
import {isBuiltIn} from "./plugins";
import {PROBLEMS} from "./ProblemsPanel";
import {PROJECT_PAGE} from "./settingsPages";
import {ModuleReason} from "./ModuleCard";
import {useMissingDisc} from "./useMissingDisc";
import {useMissingGame} from "./useMissingGame";
import {useProblems} from "./useProblems";
import {VERSIONS_TAB} from "./VersionsPanel";

interface CardProps {
  icon: IconName;
  color: string;
  title: string;
  note: string;
  on?: boolean;
  onPick: () => void;
}

function Card({icon, color, title, note, on = false, onPick}: CardProps) {
  return (
    <div className={on ? "overview-card on" : "overview-card"} onClick={onPick}>
      <IconTile icon={icon} color={color} />
      <div className="overview-about">
        <span className="strong line-name">{title}</span>
        <span className="quiet line-name">{note}</span>
      </div>
    </div>
  );
}

function Group({title, children}: {title: string; children: ReactNode}) {
  return (
    <div className="overview-group">
      <span className="form-title">{title}</span>
      <div className="overview-cards">{children}</div>
    </div>
  );
}

function MissingGame({module, send}: {module: Module; send: Send}) {
  return (
    <div className="module-about">
      <ModuleReason module={module} />
      <span className="quiet">Your project is safe. The list fills once the files are there</span>
      <div className="actions">
        <button className="action" onClick={() => send({type: "lookAgain"})}>Try again</button>
      </div>
    </div>
  );
}

export default function Overview({height, send}: PanelProps) {
  const {name, author, version} = useLatest("project");
  const {own, changed} = useStageGroups();
  const {stage: current} = useLatest("scene");
  const {talks} = useLatest("talks");
  const {cutscenes} = useLatest("cutscenes");
  const {missions} = useLatest("missions");
  const {items} = useLatest("items");
  const {effects} = useLatest("effects");
  const {about} = useLatest("plugins");
  const {scripts} = useLatest("files");
  const {places} = useLatest("stages");
  const {parts: gameParts} = useLatest("play");
  const hasPlaces = gameParts.includes("worlds");
  const hasMods = gameParts.includes("mods");
  const goTo = useGoTo();
  const word = usePlaceWord();
  const problems = useProblems();
  const missing = useMissingGame();
  const noDisc = useMissingDisc();
  const open = (stage: string) => {
    if (stage === current) openWorkspace("world");
    else send({type: "open", stage});
  };
  const stageCard = (stage: string, note: string) => (
    <Card key={stage} icon="stage" color={COLORS.stage} title={stageTitle(stage)} note={stage === current ? `${note}, open now` : note} on={stage === current} onPick={() => open(stage)} />
  );
  const parts: {place: string; icon: IconName; color: string; title: string; count: number}[] = [
    {place: "talks", icon: "talk", color: COLORS.actor, title: "Dialog", count: talks.length},
    {place: "cutscenes", icon: "scene", color: COLORS.exit, title: "Cutscenes", count: cutscenes.length},
    {place: "missions", icon: "check", color: COLORS.arrival, title: "Missions", count: missions.length},
    {place: "items", icon: "item", color: COLORS.chest, title: "Items", count: items.length},
    {place: "effects", icon: "weather", color: COLORS.water, title: "Effects", count: effects.length},
    {place: "script", icon: "script", color: COLORS.door, title: "Scripts", count: scripts.filter(({stage}) => !isBuiltIn(about, stage)).length},
    {place: "plugins", icon: "add", color: COLORS.area, title: "Plugins", count: about.filter(({builtIn}) => !builtIn).length},
  ];
  return (
    <div className="overview" style={{height}}>
      {noDisc !== undefined && <DiscNotice disc={noDisc} send={send} />}
      <div className="overview-head">
        <IconTile icon="project" color={COLORS.chest} size={44} />
        <div className="overview-about">
          <span className="dialog-title">{name}</span>
          <span className="quiet">{[version && `Version ${version}`, author && `by ${author}`].filter(Boolean).join(" ")}</span>
        </div>
        <div className="grow" />
        <button className="action" onClick={() => openPanel(VERSIONS_TAB)}>Versions</button>
        <button className="action" onClick={() => goTo(PROJECT_PAGE)}>Details</button>
        {hasMods && <button className="action" onClick={() => send({type: "exportMod"})}>Export Mod...</button>}
      </div>
      {hasPlaces && (
        <Group title={word.Many}>
          {missing !== undefined && <MissingGame module={missing} send={send} />}
          {places.map(({stage, title, objects}) => (
            <Card key={stage} icon="stage" color={COLORS.stage} title={title} note={stage === current ? "Open now" : `${objects.toLocaleString()} objects`} on={stage === current} onPick={() => open(stage)} />
          ))}
        </Group>
      )}
      {!hasPlaces && (
        <>
          <Group title={`Your ${word.many}`}>
            {own.map((stage) => stageCard(stage, "Made by you"))}
            <Card icon="add" color={COLORS.quiet} title={`New ${word.one}`} note="Start with an empty field" onPick={() => send({type: "create"})} />
          </Group>
          <Group title={`Game ${word.many} you changed`}>
            {changed.map((stage) => stageCard(stage, stage))}
            <Card icon="stage" color={COLORS.stage} title={`Open a game ${word.one}`} note={`Change ${word.a} of the game`} onPick={() => showStages(true)} />
          </Group>
        </>
      )}
      {hasMods && (
        <Group title="What is in it">
          {parts.map(({place, icon, color, title, count}) => (
            <Card key={place} icon={icon} color={color} title={title} note={count === 0 ? "None yet" : String(count)} onPick={() => goTo(place)} />
          ))}
        </Group>
      )}
      <div className="overview-check" onClick={() => turnDrawer(PROBLEMS)}>
        <Icon name={problems.length === 0 ? "check" : "warning"} size={13} color={problems.length === 0 ? COLORS.arrival : COLORS.chest} />
        <span>{problems.length === 0 ? "No problems found" : `${problemCount(problems.length)} to look at before you share it`}</span>
      </div>
    </div>
  );
}
