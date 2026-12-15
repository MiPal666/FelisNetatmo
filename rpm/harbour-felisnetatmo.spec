Name:       harbour-felisnetatmo
Summary:    Compact Netatmo weather data for Sailfish OS
Version:    1.0.1
Release:    1
Group:      Qt/Qt
License:    GPL-3.0-or-later
URL:        https://github.com/MiPal666/FelisNetatmo
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5
Requires:   sailfishsecretsdaemon
BuildRequires: pkgconfig(sailfishapp) >= 1.0.2
BuildRequires: pkgconfig(Qt5Core)
BuildRequires: pkgconfig(Qt5Qml)
BuildRequires: pkgconfig(Qt5Quick)
BuildRequires: pkgconfig(Qt5Network)
BuildRequires: pkgconfig(sailfishsecrets)
BuildRequires: desktop-file-utils
BuildRequires: qt5-qttools-linguist

%description
Shows current readings from one main indoor Netatmo station and one NAModule1
outdoor module, with a native Sailfish cover. Supports English and Czech.
Uses OAuth refresh tokens, homestatus with getstationsdata fallback, manual refresh, and user-configurable 1-60 minute automatic refresh while running. Provides stable CO2 and metric icons.

%prep
%setup -q -n %{name}-%{version}

%build
%qmake5 VERSION=%{version} RELEASE=%{release}
# SDK optflags append the weaker flag after the project flags. Normalize
# exact standalone occurrences in the generated compiler command variables.
sed -i -E '/^(CFLAGS|CXXFLAGS)[[:space:]]*=/s/-fstack-protector([[:space:]]|$)/-fstack-protector-strong\1/g' Makefile
%make_build

%install
%qmake5_install

# Use lrelease directly on .ts files instead of triggering lupdate's
# recursive source-directory scan (which can fail with EOVERFLOW on some hosts).
install -d -m 0755 %{buildroot}%{_datadir}/%{name}/translations
for ts in translations/%{name}-*.ts; do
    test -f "$ts" || continue
    qm_name="${ts##*/}"
    qm_name="${qm_name%.ts}.qm"
    lrelease -nounfinished "$ts" -qm "%{buildroot}%{_datadir}/%{name}/translations/$qm_name" || exit 1
done

desktop-file-install --delete-original --dir %{buildroot}%{_datadir}/applications %{buildroot}%{_datadir}/applications/*.desktop

%files
%license LICENSE
%doc README.md CHANGELOG.md
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
