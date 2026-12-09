# RPGCore_Butano - Butano / Game Boy Advance
# Clone https://github.com/GValiente/butano next to this directory,
# or supply LIBBUTANO=/absolute/path/to/butano-repo/butano.

TARGET          := RPGCore_Butano
BUILD           := build
LIBBUTANO       ?= ../butano/butano
PYTHON          ?= python
SOURCES         := src
INCLUDES        := include
DATA            :=
GRAPHICS        := graphics
AUDIO           :=
AUDIOBACKEND    := null
AUDIOTOOL       :=
DMGAUDIO        :=
DMGAUDIOBACKEND := null
ROMTITLE        := RPG CORE
ROMCODE         := RPGC
USERFLAGS       :=
USERCXXFLAGS    :=
USERASFLAGS     :=
USERLDFLAGS     :=
USERLIBDIRS     :=
USERLIBS        :=
DEFAULTLIBS     :=
STACKTRACE      :=
USERBUILD       :=
# Regenerate the collision header from the editable collision text before each build.
EXTTOOL         := $(PYTHON) $(CURDIR)/tools/generate_collision.py

ifndef LIBBUTANOABS
    export LIBBUTANOABS := $(realpath $(LIBBUTANO))
endif

ifeq ($(LIBBUTANOABS),)
    $(error Butano not found. Pass LIBBUTANO=/path/to/butano-repository/butano)
endif

include $(LIBBUTANOABS)/butano.mak
