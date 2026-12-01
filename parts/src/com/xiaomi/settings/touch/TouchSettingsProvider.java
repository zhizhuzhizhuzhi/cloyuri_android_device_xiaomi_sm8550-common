// SPDX-License-Identifier: Apache-2.0
package com.xiaomi.settings.touch;

import android.Manifest;
import android.content.Context;
import android.os.Binder;
import android.os.Bundle;
import android.util.Log;
import com.android.settingslib.drawer.EntriesProvider;
import com.android.settingslib.drawer.EntryController;
import com.android.settingslib.drawer.ProviderSwitch;
import com.xiaomi.settings.R;
import java.io.IOException;
import java.util.List;

public final class TouchSettingsProvider extends EntriesProvider {
    @Override protected List<EntryController> createEntryControllers() {
        return List.of(new Mode(requireContext()));
    }

    @Override public Bundle call(String method, String arg, Bundle extras) {
        requireContext().enforceCallingOrSelfPermission(Manifest.permission.WRITE_SECURE_SETTINGS,
                "Touch mode is managed from Settings");
        long identity = Binder.clearCallingIdentity();
        try { return super.call(method, arg, extras); }
        finally { Binder.restoreCallingIdentity(identity); }
    }

    private static final class Mode extends EntryController implements ProviderSwitch {
        private final Context context;
        Mode(Context context) { this.context = context; }
        @Override public String getKey() { return TouchPollingService.KEY; }
        @Override protected MetaData getMetaData() {
            return new MetaData("com.android.settings.category.ia.display")
                    .setTitle(R.string.touch_high_sampling_rate_title)
                    .setSummary(R.string.touch_high_sampling_rate_footer);
        }
        @Override public boolean isSwitchChecked() {
            try { return TouchPollingService.readMode(); }
            catch (IOException | SecurityException e) {
                Log.w("TouchSettings", "Unable to read touch mode", e);
                return false;
            }
        }
        @Override public boolean onSwitchCheckedChanged(boolean checked) {
            try { return TouchPollingService.changeMode(context, checked); }
            catch (IOException | SecurityException e) {
                Log.e("TouchSettings", "Unable to set touch mode", e);
                return false;
            }
        }
        @Override public String getSwitchErrorMessage(boolean attempted) {
            return context.getString(R.string.touch_update_failed);
        }
    }
}
