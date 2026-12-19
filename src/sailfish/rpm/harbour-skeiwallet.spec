Name:       harbour-skeiwallet
Summary:    GNU Taler wallet
Version:    0.2
Release:    1
License:    MIT and AGPLv3+
URL:        https://github.com/atomozero/SkeiWallet
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  desktop-file-utils

# libtalerwalletcore is private to the application
%define __provides_exclude_from ^%{_datadir}/.*$
%define __requires_exclude ^libtalerwalletcore.*$

%description
SkeiWallet keeps GNU Taler digital cash on the phone. wallet-core
(libtalerwalletcore, AGPL-3.0-or-later) runs inside the application.

%prep
%setup -q -n %{name}-%{version}

%build
# QTART (and QTART_BUILD) come from the environment, or --define 'qtart ...'
%qmake5 VERSION=%{version} %{?qtart:QTART=%{qtart}}
%make_build

%install
%qmake5_install
desktop-file-install --delete-original --dir %{buildroot}%{_datadir}/applications \
	%{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/dbus-1/services/org.skeiwallet.%{name}.service
%{_datadir}/icons/hicolor/*/apps/%{name}.png
