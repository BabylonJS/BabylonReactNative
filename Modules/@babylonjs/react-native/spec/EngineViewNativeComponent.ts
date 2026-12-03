import type * as React from 'react';
import type { HostComponent, ViewProps } from 'react-native';
import type { DirectEventHandler, Int32 } from 'react-native/Libraries/Types/CodegenTypes';
import codegenNativeCommands from 'react-native/Libraries/Utilities/codegenNativeCommands';
import codegenNativeComponent from 'react-native/Libraries/Utilities/codegenNativeComponent';

export type SnapshotDataReturnedEvent = Readonly<{
    data: string;
}>;

export interface NativeProps extends ViewProps {
    isTransparent?: boolean;
    antiAliasing?: Int32;
    androidView?: string;
    onSnapshotDataReturned?: DirectEventHandler<SnapshotDataReturnedEvent>;
}

export interface NativeCommands {
    takeSnapshot: (viewRef: React.ElementRef<HostComponent<NativeProps>>) => void;
}

export const Commands: NativeCommands = codegenNativeCommands<NativeCommands>({
    supportedCommands: ['takeSnapshot'],
});

export default codegenNativeComponent<NativeProps>('EngineView');
