! JTDX-VU: from WSJT-X (GPLv3), lib/smo121.f90; FT8 helpers renamed sf_* to keep
! them apart from JTDX's own versions.
subroutine sf_smo121(x,nz)

  real x(nz)

  x0=x(1)
  do i=2,nz-1
     x1=x(i)
     x(i)=0.5*x(i) + 0.25*(x0+x(i+1))
     x0=x1
  enddo

  return
end subroutine sf_smo121
