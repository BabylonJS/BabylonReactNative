import type { HostComponent } from 'react-native';
import codegenNativeCommands from 'react-native/Libraries/Utilities/codegenNativeCommands';
import type { NativeCommands, NativeProps } from './spec/EngineViewNativeComponent';

declare const global: any;

export type NativeEngineViewProps = NativeProps;

// Older package versions cache the native component in global.EngineView. Loading the codegen
// spec registers the "EngineView" view again, so reuse any cached component before requiring it.
if (!global['EngineView']) {
    const engineViewSpec: typeof import('./spec/EngineViewNativeComponent') = require('./spec/EngineViewNativeComponent');
    global['EngineView'] = engineViewSpec.default;
    global['EngineViewCommands'] = global['EngineViewCommands'] || engineViewSpec.Commands;
}

export const NativeEngineView: HostComponent<NativeEngineViewProps> = global['EngineView'];

export const NativeEngineViewCommands: NativeCommands =
    global['EngineViewCommands'] ||
    (global['EngineViewCommands'] = codegenNativeCommands<NativeCommands>({ supportedCommands: ['takeSnapshot'] }));
