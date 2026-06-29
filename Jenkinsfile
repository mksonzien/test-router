// Z-BOM SBOM 진단 — Jenkins 파이프라인
// Jenkins가 이 repo를 Git SCM으로 당겨와 공통 코어(.zbom/z-bom)로 스캔한다.
// Z_BOM_URL / Z_BOM_TOKEN 은 Jenkins 전역 환경변수에서 주입(레포에 시크릿 미포함).
pipeline {
  agent any
  stages {
    stage('체크아웃') {
      steps { checkout scm }
    }
    stage('SBOM 진단 (공통 코어)') {
      steps {
        sh '''
          chmod +x .zbom/z-bom || true
          bash .zbom/z-bom scan \
            --type code \
            --name "${JOB_NAME}#${BUILD_NUMBER}" \
            --src .
        '''
      }
    }
    stage('빌드 리포트 생성') {
      steps {
        sh 'bash .zbom/z-bom render-jenkins'
        archiveArtifacts artifacts: 'zbom-report.html,summary.json', fingerprint: true
      }
    }
  }
  post {
    always { echo 'Z-BOM 파이프라인 종료 — 아티팩트(zbom-report.html) 확인' }
  }
}
