import type {Edit, SceneObject, Send} from "./protocol";
import Row from "./Row";
import Section from "./Section";
import SettingField from "./SettingField";
import {readSetting, settingsOf, writeSetting} from "./settings";
import {useLatest} from "./store";
import TextField from "./TextField";

interface Props {
  object: SceneObject;
  edit: (change: Edit) => void;
  send: Send;
}

export default function SettingsSection({object, edit, send}: Props) {
  const {objects} = useLatest("scene");
  return (
    <Section title="Settings">
      {settingsOf(object.name).map((setting) => (
        <SettingField
          key={setting.label}
          setting={setting}
          value={readSetting(setting, object)}
          onChange={(value) => edit(writeSetting(setting, object, value))}
          object={object}
          objects={objects}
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
