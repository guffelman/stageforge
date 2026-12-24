import Dialog from "./Dialog";
import {COLORS} from "./Icon";
import {stageTitle} from "./names";
import type {Command, GameCommand, Question, Send} from "./protocol";
import {closeQuestion, useLatest} from "./store";

interface Choice {
  title: string;
  command: Command | null;
}

interface Prompt {
  title: string;
  note: string;
  choices: Choice[];
}

const UNSAVED = {icon: "save", color: COLORS.path} as const;
const RUNNING = {icon: "game", color: COLORS.arrival} as const;
const LOST = "Anything you have not saved in the game is lost";

function askRunning(command: GameCommand): Prompt {
  const sure = {...command, sure: true};
  switch (command.type) {
    case "playGame":
      return {
        title: "The game is still running",
        note: `Restarting closes it first. ${LOST}`,
        choices: [{title: "Restart the game", command: sure}, {title: "Keep playing", command: null}],
      };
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
    case "quit":
      return {
        title: "The game is still running",
        note: `Leaving closes it too. ${LOST}`,
        choices: [{title: "Close both", command: sure}, {title: "Stay here", command: null}],
      };
  }
}

function promptFor(question: Question, stage: string): Prompt {
  switch (question.reason) {
    case "unsaved":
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
      return askRunning(question.command);
  }
}

export default function Confirm({send}: {send: Send}) {
  const question = useLatest("question");
  const {stage} = useLatest("scene");
  if (question === null) return null;
  const {title, note, choices} = promptFor(question, stage);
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
