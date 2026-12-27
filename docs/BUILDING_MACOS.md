# Building DeaDBeeF on macOS

A git checkout is needed. The source tarball is not enough: it doesn't have the prebuilt libraries, which are in the
`osx/deps` submodule.

* Install Xcode. The latest one is the best, but older versions will usually keep working for a year or two.
* Run `sudo xcode-select --install` - This will configure git and command line build tools
* Clone the repository, and get the submodules:

```
git clone https://github.com/DeaDBeeF-Player/deadbeef.git
cd deadbeef
git submodule update --init
```

## Command line

* Run `xcodebuild -project osx/deadbeef.xcodeproj -target DeaDBeeF -configuration Release`
* The output will be located here: `osx/build/Release/DeaDBeeF.app`

## Xcode UI

* Open the `osx/deadbeef.xcodeproj` in Xcode, and build/run from there
