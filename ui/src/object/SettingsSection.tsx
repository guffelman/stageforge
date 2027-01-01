import Row from "../controls/Row";
import Section from "../controls/Section";
import TextField from "../controls/TextField";
import {readSetting, settingsOf, writeSetting} from "../courage";
import type {Edit, SceneObject, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import SettingField from "./SettingField";

interface Props {
  object: SceneObject;
  edit: (change: Edit) => void;
  send: Send;
}

export default function SettingsSection({object, edit, send}: Props) {
  const {objects, gone} = useLatest("scene");
  return (
    <Section title="Settings">
      {settingsOf(object.name).map((setting) => (
        <SettingField
          key={setting.label}
          setting={setting}
          value={readSetting(setting, object)}
          onChange={(value) => edit(writeSetting(setting, object, value))}
          object={object}
          objects={[...objects, ...gone]}
          send={send}
        />
      ))}
      <Row label="All of it">
        <TextField
          value={object.params}
          onCommit={(params) => {
            if (/^[0-9a-fA-F]{1,8}$/.test(params)) edit({params});
          }}
        />
      </Row>
    </Section>
  );
}
