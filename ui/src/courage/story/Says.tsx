import Picker from "../../controls/Picker";
import type {Send} from "../../state/protocol";
import {useGoTo, useLatest} from "../../state/store";
import {newTalk, NO_TALK, talkPlace, talkTitle} from "./talks";

interface Props {
  value: number;
  onChange: (value: number) => void;
  send: Send;
}

export default function Says({value, onChange, send}: Props) {
  const {talks} = useLatest("talks");
  const goTo = useGoTo();
  const isOwn = talks.some(({number}) => number === value);
  const write = () => {
    const talk = newTalk(talks);
    send({type: "editTalk", talk});
    onChange(talk.number);
    goTo(talkPlace(talk.number));
  };
  return (
    <>
      <Picker
        value={talkTitle(talks, value)}
        chosen={String(value)}
        options={[{key: String(NO_TALK), title: "Nothing"}, ...talks.map(({number, name}) => ({key: String(number), title: name}))]}
        onPick={(key) => onChange(Number(key))}
      />
      <button className="link" onClick={isOwn ? () => goTo(talkPlace(value)) : write}>
        {isOwn ? "Edit the conversation" : "Write a new one"}
      </button>
    </>
  );
}
