! JTDX-VU: from WSJT-X (GPLv3), lib/nuttal_window.f90; FT8 helpers renamed sf_* to keep
! them apart from JTDX's own versions.
subroutine sf_nuttal_window(win,n)
  real win(n)

  pi=4.0*atan(1.0)
  a0=0.3635819
  a1=-0.4891775;
  a2=0.1365995;
  a3=-0.0106411;
  do i=1,n
     win(i)=a0+a1*cos(2*pi*(i-1)/(n))+ &
          a2*cos(4*pi*(i-1)/(n))+ &
          a3*cos(6*pi*(i-1)/(n))
  enddo
  return
end subroutine sf_nuttal_window
