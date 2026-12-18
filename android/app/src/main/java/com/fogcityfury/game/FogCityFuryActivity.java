package com.fogcityfury.game;

import java.io.File;
import org.libsdl.app.SDLActivity;

/** The game's only screen. Everything happens in native code on top of SDL2: libmain_vk.so (the Vulkan renderer) where
 *  the phone's Vulkan driver can run it, else libmain.so (OpenGL ES 3.0). Both are built from src/game.cpp.
 *
 *  5.3.0 which one: libvkprobe.so says whether there is a Vulkan 1.3 device with push descriptors. The Vulkan game
 *  leaves a file, vk_trying, here when it starts and removes it after five seconds of drawing; if it is still there the
 *  next time (it crashed or hung), the OpenGL ES game is used from then on (vk_off). A file named use_gles in the app's
 *  storage asks for OpenGL ES too. 5.3.2 vk_off holds only until the app is updated: each new build is tried again. */
public class FogCityFuryActivity extends SDLActivity {
    static native boolean vulkanUsable();

    private boolean pickVulkan() {
        try {
            File dir = getFilesDir(), trying = new File(dir, "vk_trying"), off = new File(dir, "vk_off");
            long installed = getPackageManager().getPackageInfo(getPackageName(), 0).lastUpdateTime;
            if (off.exists() && off.lastModified() < installed) off.delete();   // (5.3.2 a new build gets a fresh try)
            if (new File(dir, "use_gles").exists() || off.exists()) return false;
            if (trying.exists()) { trying.delete(); off.createNewFile(); return false; }   // (the last try did not get going)
            System.loadLibrary("vkprobe");
            if (!vulkanUsable()) return false;
            trying.createNewFile();
            return true;
        } catch (Throwable t) {
            return false;
        }
    }

    private Boolean vulkan;   // (decided once: SDL asks for the libraries more than once, to load them and to find main)

    @Override
    protected String[] getLibraries() {
        if (vulkan == null) vulkan = pickVulkan();
        return new String[] { "SDL2", vulkan ? "main_vk" : "main" };
    }
}
