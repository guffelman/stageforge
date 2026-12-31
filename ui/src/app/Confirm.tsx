import Dialog from "../controls/Dialog";
import NameStage from "../stage/NameStage";
import {COLORS} from "../controls/Icon";
import {stageTitle} from "../courage";
import {PICK_DISC} from "../project/DiscNotice";
import type {Command, GameCommand, Live, Play, Question, Send} from "../state/protocol";
import {closeQuestion, useLatest} from "../state/store";

interface Choice {
  title: string;
  command: Command | null;
}

type Asked = Exclude<Question, {reason: "stageName"}>;

interface Prompt {
  title: string;
  note: string;
  choices: Choice[];
}

const UNSAVED = {icon: "save", color: COLORS.path} as const;
const RUNNING = {icon: "game", color: COLORS.arrival} as const;
const LOST = "Anything you have not saved in the game is lost";

function askRunning(command: GameCommand, live: Live): Prompt {
  const sure = {...command, sure: true};
  switch (command.type) {
    case "playGame": {
      const move: Choice = {title: "Move the game here", command: {...command, move: true}};
      return {
        title: "The game is still running",
        note: `Restarting closes it first. ${LOST}`,
        choices: [
          ...(live.connected ? [move] : []),
          {title: "Restart the game", command: sure},
          {title: "Keep playing", command: null},
        ],
      };
    }
    case "stopGame":
      return {
        title: "Stop the game?",
        note: LOST,
        choices: [{title: "Stop the game", command: sure}, {title: "Keep playing", command: null}],
      };
    case "openProject":
    case "createProject":
    case "copyProject":
      return {
        title: "The game is still running",
        note: `Changing project closes it first. ${LOST}`,
        choices: [{title: "Close the game", command: sure}, {title: "Stay here", command: null}],
      };
    case "goBackTo":
    case "bringBack":
      return {
        title: "The game is still running",
        note: `Going back closes it first. ${LOST}`,
        choices: [{title: "Close the game", command: sure}, {title: "Stay here", command: null}],
      };
    case "quit":
      return {
        title: "The game is still running",
        note: `Leaving closes it too. ${LOST}`,
        choices: [{title: "Close both", command: sure}, {title: "Stay here", command: null}],
      };
  }
}

const titleOf = ({framework, frameworks}: Play) => frameworks.find(({id}) => id === framework)?.title ?? "the game";

function promptFor(question: Asked, stage: string, hasLastSave: boolean, live: Live, play: Play): Prompt {
  switch (question.reason) {
    case "unsaved":
      if (question.command.type === "exportMod") {
        return {
          title: "Save before exporting?",
          note: "The mod only holds what you have saved",
          choices: [
            {title: "Save and export", command: {...question.command, save: true}},
            ...(hasLastSave ? [{title: "Export the last save", command: {...question.command, save: false}}] : []),
            {title: "Not now", command: null},
          ],
        };
      }
      return {
        title: `Save your changes to ${stageTitle(stage)}?`,
        note: "They are lost if you leave without saving",
        choices: [
          {title: "Save", command: {...question.command, save: true}},
          {title: "Leave without saving", command: {...question.command, save: false}},
          {title: "Stay here", command: null},
        ],
      };
    case "running":
      return askRunning(question.command, live);
    case "disc":
      return {
        title: "Play needs your game disc",
        note: "Choose the file of your disc. Stageforge remembers it",
        choices: [{title: PICK_DISC, command: {type: "chooseDisc"}}, {title: "Not now", command: null}],
      };
    case "program":
      return {
        title: `Play needs ${titleOf(play)}`,
        note: "Choose where it is installed. Stageforge remembers it",
        choices: [{title: "Choose", command: {...question.command, choose: true}}, {title: "Not now", command: null}],
      };
  }
}

export default function Confirm({send}: {send: Send}) {
  const question = useLatest("question");
  const {stage} = useLatest("scene");
  const {saved, outdated} = useLatest("project");
  const live = useLatest("live");
  const play = useLatest("play");
  if (question === null) return null;
  if (question.reason === "stageName") return <NameStage command={question.command} send={send} />;
  const {title, note, choices} = promptFor(question, stage, saved && !outdated, live, play);
  const choose = (command: Command | null) => {
    closeQuestion();
    if (command !== null) send(command);
  };
  return (
    <Dialog
      {...(question.reason === "unsaved" ? UNSAVED : RUNNING)}
      title={title}
      note={note}
      actions={choices.map((choice) => ({title: choice.title, onPick: () => choose(choice.command)}))}
      onClose={closeQuestion}
    />
  );
}
