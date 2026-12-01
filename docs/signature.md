# Plug-in signatures

Production vehiqlabs software runs only plug-ins that vehiqlabs has signed. A maker sends a plug-in that passes the conformance kit to vehiqlabs; after our own tests we sign that exact file and return its signature. There is no compatibility mark. The signing tools are ours and are not part of this kit.

## The signature file

The signature is a file named after the plug-in with `.sig` appended: `example_vci.dll` comes with `example_vci.dll.sig`. Place it beside the plug-in, in the same folder, and ship both together.

## After signing

The signature covers the exact file. Any change to the file after signing, even of one byte, makes it fail, and the plug-in is not loaded. Operating-system code signing (Authenticode, macOS code signing) changes the file, so apply it before you send the plug-in to vehiqlabs; it comes on top of the vehiqlabs signature and does not replace it.

## New builds

Every new build of a plug-in needs a new signature. vehiqlabs can withdraw a signed build, for example one with a known flaw; it then no longer loads.

## Static plug-ins

A plug-in compiled into a program (`vehiqlabs_VCI_STATIC`, as on iOS) has no signature file.
