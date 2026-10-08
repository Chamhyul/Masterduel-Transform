# Premiere Effect

Adobe Premiere Pro 효과 프로젝트를 모아 관리하는 작업공간입니다.

## 폴더 구성

```text
premiere effect/
├── MasterDuel-Transform/    # 기존 Transform 효과 프로젝트
│   ├── AutoTransform/      # 소스 및 macOS·Windows 빌드 설정
│   │   └── build/          # 기본 빌드 결과
│   ├── tests/              # 회귀 테스트
│   ├── docs/               # UI 이미지 등 프로젝트 자료
│   ├── build/              # 기존 시험 버전별 빌드 결과
│   ├── releases/           # 설치 패키지
│   ├── installer_win.iss   # Windows 설치 프로그램 설정
│   ├── AGENT.md            # Transform 구현·유지보수 사양
│   └── README.md           # 사용법 및 프로젝트 안내
├── local_sdk/              # 효과 프로젝트들이 공유하는 Adobe SDK (Git 제외)
├── LICENSE                 # 공통 라이선스
└── README.md
```

## 프로젝트

- [MasterDuel Transform](MasterDuel-Transform/README.md): 키프레임 없이 위치·크기를 자동 변환하는 효과.

새 효과는 루트에 별도 프로젝트 폴더를 추가하고, 소스·문서·테스트·빌드 결과·설치 패키지를 해당 폴더 안에서 관리합니다. Adobe SDK는 루트의 `local_sdk/`를 공유합니다.

## Transform 개발 명령

작업공간 루트에서 다음과 같이 실행합니다.

```bash
bash MasterDuel-Transform/AutoTransform/Mac/build.sh
bash MasterDuel-Transform/tests/run-preset-tests.sh
bash MasterDuel-Transform/AutoTransform/Mac/package.sh
```

Windows에서는 `MasterDuel-Transform/AutoTransform/Win/AutoTransform.sln`을 열고, 설치 프로그램은 `MasterDuel-Transform/installer_win.iss`로 생성합니다. 설치 패키지는 `MasterDuel-Transform/releases/`에 저장됩니다.
