import type {Edit, ListedObject, SceneObject, Send} from "./protocol";
import Section from "./Section";
import SettingField from "./SettingField";
import {readSetting, settingsOf, writeSetting} from "./settings";
import TextField from "./TextField";

interface Props {
  object: SceneObject;
  objects: ListedObject[];
  edit: (change: Edit) => void;
  send: Send;
}

export default function SettingsSection({object, objects, edit, send}: Props) {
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
      <div className="pair">
        <span className="label">All of it</span>
        <TextField
          value={object.params}
          onCommit={(params) => {
            if (/^[0-9a-fA-F]{1,8}$/.test(params)) edit({params});
          }}
        />
      </div>
    </Section>
  );
}
