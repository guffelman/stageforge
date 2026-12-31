import {createRoot} from "@getcreact/creact";

import App from "./app/App";
import "./app/theme.css";
import "./app/app.css";
import "./stage/view.css";
import "./world/world.css";
import "./controls/controls.css";
import "./controls/list.css";
import "./assets/browser.css";
import "./play/console.css";
import "./object/inspector.css";
import "./app/menu.css";
import "./play/play.css";
import "./play/profile.css";
import "./app/dialog.css";
import "./script/script.css";
import "./project/settings.css";
import "./app/guide.css";
import "./assets/sound.css";
import "./courage/content/moves.css";
import "./courage/story/talk.css";
import "luauflow/editor.css";
import "./app/workspace.css";

createRoot().render(<App />);
