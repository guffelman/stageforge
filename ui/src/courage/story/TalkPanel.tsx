import Empty from "../../controls/Empty";
import {COLORS} from "../../controls/Icon";
import PageList from "../../controls/PageList";
import type {PanelProps} from "../../controls/panel";
import Segments from "../../controls/Segments";
import TextField from "../../controls/TextField";
import type {Send, Talk} from "../../state/protocol";
import {useGoTo, useLatest, usePlace} from "../../state/store";
import {objectTitle} from "../names";
import {newTalk, saysTalk, talkPlace, WINDOWS} from "./talks";
import TalkSteps from "./TalkSteps";

const HEAD = 36;

function Speakers({number, send}: {number: number; send: Send}) {
  const {objects} = useLatest("scene");
  const speakers = objects.filter((object) => saysTalk(object, number));
  if (speakers.length === 0) return <span className="quiet">Select a character and pick this under Says</span>;
  const [first] = speakers;
  const more = speakers.length > 1 ? ` and ${speakers.length - 1} more` : "";
  return (
    <button className="link centered" onClick={() => send({type: "select", id: first.id, frame: true})}>
      {`Said by ${objectTitle(first)}${more}`}
    </button>
  );
}

function Editor({talk, height, send}: {talk: Talk; height: number; send: Send}) {
  const change = (part: Partial<Talk>) => send({type: "editTalk", talk: {...talk, ...part}});
  return (
    <div className="column grow">
      <div className="panel-bar">
        <div className="talk-name">
          <TextField value={talk.name} onCommit={(name) => name.trim() !== "" && change({name: name.trim()})} />
        </div>
        <Segments options={WINDOWS} value={talk.window} onPick={(window) => change({window})} />
        <Speakers number={talk.number} send={send} />
        <div className="grow" />
        <button className="action" onClick={() => send({type: "removeTalk", number: talk.number})}>Remove</button>
      </div>
      <div className="talk-page" style={{height: height - HEAD}}>
        <TalkSteps steps={talk.steps} talk={talk.name} onChange={(steps) => change({steps})} />
      </div>
    </div>
  );
}

export default function TalkPanel({height, send}: PanelProps) {
  const {talks, problem} = useLatest("talks");
  const place = usePlace("talks");
  const goTo = useGoTo();
  const shown = talks.find(({number}) => talkPlace(number) === place) ?? talks[0];
  const create = (name: string) => {
    const talk = newTalk(talks, name);
    send({type: "editTalk", talk});
    goTo(talkPlace(talk.number));
  };
  return (
    <div className="settings" style={{height}}>
      <PageList
        pages={talks}
        shown={shown?.number}
        placeOf={talkPlace}
        icon="talk"
        color={COLORS.stage}
        title="New conversation"
        onCreate={create}
      >
        {problem !== "" && <div className="talk-problem">{problem}</div>}
      </PageList>
      {shown === undefined ? (
        <Empty icon="talk" text="Write what the characters and signs of your mod say" height={height} />
      ) : (
        <Editor key={shown.number} talk={shown} height={height} send={send} />
      )}
    </div>
  );
}
